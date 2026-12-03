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

/**
 * GET http(s)://host/path into `out` (NUL-terminated).
 * @param secure  true for HTTPS, false for plain HTTP
 * @return true when the response was read completely and fits in `cap`
 */
bool http_get(const char * host, const char * path, bool secure, char * out, size_t cap);

#ifdef __cplusplus
}
#endif

#endif /* HTTP_GET_H */
