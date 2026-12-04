/**
 * @file http_get.c
 */

#include "http_get.h"

#ifdef _WIN32

#include <windows.h>
#include <winhttp.h>
#pragma comment(lib, "winhttp.lib")

/* Uses the system's WinHTTP, so the simulator needs no extra libraries and
 * picks up the PC's proxy settings. The buffer is filled in full or not at all,
 * so callers never parse a truncated reply. */
bool http_get(const char * host, const char * path, bool secure, char * out, size_t cap)
{
    wchar_t whost[256];
    wchar_t wpath[1024];
    if(MultiByteToWideChar(CP_UTF8, 0, host, -1, whost, 256) == 0) return false;
    if(MultiByteToWideChar(CP_UTF8, 0, path, -1, wpath, 1024) == 0) return false;

    bool ok = false;
    size_t used = 0;

    HINTERNET session = WinHttpOpen(L"DigitalClockSim/1.0", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
                                    WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if(session == NULL) return false;
    WinHttpSetTimeouts(session, 5000, 5000, 5000, 10000);

    HINTERNET connect = WinHttpConnect(session, whost, secure ? INTERNET_DEFAULT_HTTPS_PORT : INTERNET_DEFAULT_HTTP_PORT, 0);
    HINTERNET request = NULL;
    if(connect) {
        request = WinHttpOpenRequest(connect, L"GET", wpath, NULL, WINHTTP_NO_REFERER,
                                     WINHTTP_DEFAULT_ACCEPT_TYPES, secure ? WINHTTP_FLAG_SECURE : 0);
    }

    if(request &&
       WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) &&
       WinHttpReceiveResponse(request, NULL)) {

        ok = true;
        DWORD available = 0;
        while(WinHttpQueryDataAvailable(request, &available) && available > 0) {
            if(used + available >= cap) {       /* leave room for the terminator */
                ok = false;
                break;
            }
            DWORD read = 0;
            if(!WinHttpReadData(request, out + used, available, &read)) {
                ok = false;
                break;
            }
            used += read;
        }
    }

    if(ok) out[used] = '\0';
    else if(cap > 0) out[0] = '\0';

    if(request) WinHttpCloseHandle(request);
    if(connect) WinHttpCloseHandle(connect);
    WinHttpCloseHandle(session);
    return ok;
}

#else

/* Non-Windows simulator builds have no HTTP client yet, so weather stays off. */
bool http_get(const char * host, const char * path, bool secure, char * out, size_t cap)
{
    (void)host;
    (void)path;
    (void)secure;
    if(cap > 0) out[0] = '\0';
    return false;
}

#endif
