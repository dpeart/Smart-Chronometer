/**
 * @file http_get.h
 *
 * Simulator-only HTTP GET, using WinHTTP on Windows. Blocking: call from a
 * worker thread, never from the LVGL thread.
 */

#ifndef HTTP_GET_H
#define HTTP_GET_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/**
 * GET http(s)://host/path into `out` (NUL-terminated).
 * @param secure  true for HTTPS, false for plain HTTP
 * @return true when the server answered 200 and the reply fits in `cap`
 */
bool http_get(const char * host, const char * path, bool secure, char * out, size_t cap);

/**
 * Like http_get, with a port (0 for the scheme's default) and an optional
 * bearer token sent as "Authorization: Bearer <token>".
 * @param status  receives the HTTP status code, or 0 when no reply arrived; may be NULL
 * @return true when the server answered 200 and the reply fits in `cap`
 */
bool http_get_ex(const char * host, uint16_t port, const char * path, bool secure,
                 const char * bearer_token, char * out, size_t cap, int * status);

#ifdef __cplusplus
}
#endif

#endif /* HTTP_GET_H */
