/**
 * @file ntp_udp.c
 */

#include "ntp_udp.h"

#include <string.h>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#pragma comment(lib, "ws2_32.lib")
typedef SOCKET sock_t;
#define INVALID_SOCK INVALID_SOCKET
#else
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
typedef int sock_t;
#define INVALID_SOCK (-1)
#define closesocket close
#endif

static sock_t sock = INVALID_SOCK;

/* Bound to loopback only, so the test port is not reachable from the network. */
bool ntp_udp_open(uint16_t port)
{
#ifdef _WIN32
    WSADATA wsa;
    if(WSAStartup(MAKEWORD(2, 2), &wsa) != 0) return false;
#endif

    sock = socket(AF_INET, SOCK_DGRAM, 0);
    if(sock == INVALID_SOCK) return false;

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof addr);
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    if(bind(sock, (struct sockaddr *)&addr, sizeof addr) != 0) {
        closesocket(sock);
        sock = INVALID_SOCK;
        return false;
    }

#ifdef _WIN32
    u_long nonblocking = 1;
    ioctlsocket(sock, FIONBIO, &nonblocking);
#else
    fcntl(sock, F_SETFL, fcntl(sock, F_GETFL, 0) | O_NONBLOCK);
#endif
    return true;
}

/* Non-blocking so the LVGL loop never waits on the network. */
bool ntp_udp_receive(uint8_t * buf, size_t cap, size_t * len)
{
    if(sock == INVALID_SOCK) return false;

    /* Negative means nothing is waiting (non-blocking socket) or an error we
     * can ignore here: either way there is no packet to process. */
    int n = recvfrom(sock, (char *)buf, (int)cap, 0, NULL, NULL);
    if(n < 0) return false;

    *len = (size_t)n;
    return true;
}

void ntp_udp_close(void)
{
    if(sock != INVALID_SOCK) {
        closesocket(sock);
        sock = INVALID_SOCK;
    }
#ifdef _WIN32
    WSACleanup();
#endif
}
