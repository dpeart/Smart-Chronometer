/**
 * @file config_server.c
 *
 * One connection at a time, closed after each reply: enough for a settings
 * page, and simple. The server never touches LVGL; drivers notice saved changes
 * through config_store_version().
 */

#include "config_server.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cJSON.h"
#include "config_store.h"
#include "ha_driver.h"

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#pragma comment(lib, "ws2_32.lib")
typedef SOCKET sock_t;
#define INVALID_SOCK INVALID_SOCKET
#else
#include <netinet/in.h>
#include <pthread.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
typedef int sock_t;
#define INVALID_SOCK (-1)
#define closesocket close
#endif

#define REQUEST_MAX 16384

/* Generated at build time from core/web/config_page.html. */
extern const char config_page_html[];
extern const size_t config_page_html_len;

static sock_t listen_sock = INVALID_SOCK;
static uint16_t server_port;

typedef struct {
    char method[8];
    char path[128];
    char host[128];
    char content_type[64];
    long content_length;
    const char * body;
} request_t;

static bool send_all(sock_t s, const char * data, size_t len)
{
    while(len > 0) {
        int n = send(s, data, (int)(len > 65536 ? 65536 : len), 0);
        if(n <= 0) return false;
        data += n;
        len -= (size_t)n;
    }
    return true;
}

static void respond(sock_t s, int status, const char * reason, const char * type,
                    const char * body, size_t len)
{
    char head[768];
    int n = snprintf(head, sizeof head,
        "HTTP/1.1 %d %s\r\n"
        "Content-Type: %s\r\n"
        "Content-Length: %u\r\n"
        "Cache-Control: no-store\r\n"
        "X-Content-Type-Options: nosniff\r\n"
        "X-Frame-Options: DENY\r\n"
        "Content-Security-Policy: default-src 'none'; style-src 'unsafe-inline'; "
        "script-src 'unsafe-inline'; connect-src 'self'; form-action 'none'; frame-ancestors 'none'\r\n"
        "Connection: close\r\n\r\n",
        status, reason, type, (unsigned)len);
    if(n > 0 && (size_t)n < sizeof head && send_all(s, head, (size_t)n)) send_all(s, body, len);
}

static void respond_json(sock_t s, int status, const char * reason, const char * json)
{
    respond(s, status, reason, "application/json; charset=utf-8", json, strlen(json));
}

static void respond_error(sock_t s, int status, const char * reason, const char * message)
{
    cJSON * root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "error", message);
    char * json = cJSON_PrintUnformatted(root);
    cJSON_Delete(root);
    respond_json(s, status, reason, json ? json : "{\"error\":\"out of memory\"}");
    cJSON_free(json);
}

static bool name_is(const char * line, size_t name_len, const char * name)
{
    if(strlen(name) != name_len) return false;
    for(size_t i = 0; i < name_len; i++) {
        if(tolower((unsigned char)line[i]) != name[i]) return false;
    }
    return true;
}

static void copy_value(char * dst, size_t cap, const char * v, size_t len)
{
    while(len && (*v == ' ' || *v == '\t')) { v++; len--; }
    while(len && (v[len - 1] == ' ' || v[len - 1] == '\t')) len--;
    if(len >= cap) len = cap - 1;
    memcpy(dst, v, len);
    dst[len] = '\0';
}

/* Reads the request line and the few headers this server cares about.
 * `buf` holds the header block, NUL-terminated after "\r\n\r\n". */
static bool parse_head(char * buf, request_t * req)
{
    memset(req, 0, sizeof *req);
    req->content_length = 0;

    char * line_end = strstr(buf, "\r\n");
    if(line_end == NULL) return false;
    *line_end = '\0';

    char target[256];
    if(sscanf(buf, "%7s %255s", req->method, target) != 2) return false;
    char * query = strchr(target, '?');
    if(query) *query = '\0';
    if(strlen(target) >= sizeof req->path) return false;
    strcpy(req->path, target);

    for(char * line = line_end + 2; *line && strncmp(line, "\r\n", 2) != 0;) {
        char * end = strstr(line, "\r\n");
        if(end == NULL) break;
        char * colon = memchr(line, ':', (size_t)(end - line));
        if(colon) {
            size_t name_len = (size_t)(colon - line);
            const char * value = colon + 1;
            size_t value_len = (size_t)(end - value);
            if(name_is(line, name_len, "host")) {
                copy_value(req->host, sizeof req->host, value, value_len);
            } else if(name_is(line, name_len, "content-type")) {
                copy_value(req->content_type, sizeof req->content_type, value, value_len);
            } else if(name_is(line, name_len, "content-length")) {
                char num[24];
                copy_value(num, sizeof num, value, value_len);
                char * stop = NULL;
                req->content_length = strtol(num, &stop, 10);
                if(stop == num || *stop != '\0' || req->content_length < 0) return false;
            }
        }
        line = end + 2;
    }
    return true;
}

/* Only a request addressed to this server by its loopback name is served, so a
 * web page cannot reach the API through a DNS name that points at 127.0.0.1. */
static bool host_allowed(const char * host)
{
    char a[64], b[64];
    snprintf(a, sizeof a, "127.0.0.1:%u", (unsigned)server_port);
    snprintf(b, sizeof b, "localhost:%u", (unsigned)server_port);
    return strcmp(host, a) == 0 || strcmp(host, b) == 0;
}

static bool starts_with_nocase(const char * s, const char * prefix)
{
    for(; *prefix; s++, prefix++) {
        if(tolower((unsigned char)*s) != *prefix) return false;
    }
    return true;
}

static void route(sock_t s, const request_t * req)
{
    bool get = strcmp(req->method, "GET") == 0;
    bool post = strcmp(req->method, "POST") == 0;

    if(strcmp(req->path, "/") == 0) {
        if(!get) { respond_error(s, 405, "Method Not Allowed", "Use GET"); return; }
        respond(s, 200, "OK", "text/html; charset=utf-8", config_page_html, config_page_html_len);
        return;
    }

    if(strcmp(req->path, "/api/config") == 0) {
        if(get) {
            app_config_t cfg;
            config_store_get(&cfg);
            char * json = config_to_json(&cfg, false);
            if(json) respond_json(s, 200, "OK", json);
            else respond_error(s, 500, "Internal Server Error", "Out of memory");
            config_json_free(json);
        } else if(post) {
            /* A JSON content type cannot be sent cross-site without a CORS
             * preflight, which this server never approves. */
            if(!starts_with_nocase(req->content_type, "application/json")) {
                respond_error(s, 415, "Unsupported Media Type", "Send the settings as application/json");
                return;
            }
            char err[160];
            if(!config_store_update(req->body, err, sizeof err)) {
                respond_error(s, 400, "Bad Request", err);
                return;
            }
            app_config_t cfg;
            config_store_get(&cfg);
            char * json = config_to_json(&cfg, false);
            if(json) respond_json(s, 200, "OK", json);
            else respond_error(s, 500, "Internal Server Error", "Out of memory");
            config_json_free(json);
            printf("Config: settings saved to %s\n", config_store_path());
        } else {
            respond_error(s, 405, "Method Not Allowed", "Use GET or POST");
        }
        return;
    }

    if(strcmp(req->path, "/api/status") == 0) {
        if(!get) { respond_error(s, 405, "Method Not Allowed", "Use GET"); return; }
        char * json = ha_driver_status_json();
        if(json) respond_json(s, 200, "OK", json);
        else respond_error(s, 500, "Internal Server Error", "Out of memory");
        config_json_free(json);
        return;
    }

    respond_error(s, 404, "Not Found", "Not found");
}

static void handle(sock_t s)
{
    static char buf[REQUEST_MAX + 1];
    size_t used = 0;
    char * head_end = NULL;

    /* Read until the end of the headers. */
    while(head_end == NULL) {
        if(used >= REQUEST_MAX) { respond_error(s, 431, "Request Header Fields Too Large", "Too large"); return; }
        int n = recv(s, buf + used, (int)(REQUEST_MAX - used), 0);
        if(n <= 0) return;
        used += (size_t)n;
        buf[used] = '\0';
        head_end = strstr(buf, "\r\n\r\n");
    }

    size_t head_len = (size_t)(head_end - buf) + 4;
    request_t req;
    char saved = buf[head_len];
    buf[head_len] = '\0';
    bool parsed = parse_head(buf, &req);
    buf[head_len] = saved;
    if(!parsed) { respond_error(s, 400, "Bad Request", "Malformed request"); return; }

    if(!host_allowed(req.host)) { respond_error(s, 403, "Forbidden", "Unexpected Host header"); return; }

    if((size_t)req.content_length > REQUEST_MAX - head_len) {
        respond_error(s, 413, "Payload Too Large", "Too large");
        return;
    }

    /* Read the rest of the body. */
    size_t want = head_len + (size_t)req.content_length;
    while(used < want) {
        int n = recv(s, buf + used, (int)(want - used), 0);
        if(n <= 0) return;
        used += (size_t)n;
    }
    buf[want] = '\0';
    req.body = buf + head_len;

    route(s, &req);
}

#ifdef _WIN32
static DWORD WINAPI server_thread(LPVOID unused)
#else
static void * server_thread(void * unused)
#endif
{
    (void)unused;
    for(;;) {
        sock_t client = accept(listen_sock, NULL, NULL);
        if(client == INVALID_SOCK) continue;

        /* A client that stops sending must not hold the server forever. */
#ifdef _WIN32
        DWORD timeout = 3000;
        setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, (const char *)&timeout, sizeof timeout);
#else
        struct timeval timeout = { 3, 0 };
        setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof timeout);
#endif
        handle(client);
        closesocket(client);
    }
#ifndef _WIN32
    return NULL;
#endif
}

bool config_server_start(uint16_t port)
{
#ifdef _WIN32
    WSADATA wsa;
    if(WSAStartup(MAKEWORD(2, 2), &wsa) != 0) return false;
#endif

    listen_sock = socket(AF_INET, SOCK_STREAM, 0);
    if(listen_sock == INVALID_SOCK) return false;

#ifdef _WIN32
    /* Stops another program from binding the same port and taking the requests. */
    BOOL exclusive = TRUE;
    setsockopt(listen_sock, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, (const char *)&exclusive, sizeof exclusive);
#endif

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof addr);
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);     /* this PC only */

    if(bind(listen_sock, (struct sockaddr *)&addr, sizeof addr) != 0 || listen(listen_sock, 4) != 0) {
        printf("Config: port %u is in use; the settings page is not available\n", (unsigned)port);
        closesocket(listen_sock);
        listen_sock = INVALID_SOCK;
        return false;
    }
    server_port = port;

#ifdef _WIN32
    HANDLE thread = CreateThread(NULL, 0, server_thread, NULL, 0, NULL);
    if(thread == NULL) return false;
    CloseHandle(thread);
#else
    pthread_t thread;
    if(pthread_create(&thread, NULL, server_thread, NULL) != 0) return false;
    pthread_detach(thread);
#endif

    printf("Config: settings page at http://127.0.0.1:%u/\n", (unsigned)port);
    return true;
}
