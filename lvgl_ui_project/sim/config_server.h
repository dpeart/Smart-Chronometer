/**
 * @file config_server.h
 *
 * Simulator glue: serves the settings page (core/web/config_page.html) and its
 * JSON API at http://127.0.0.1:8080/ from a worker thread. Loopback only, so
 * other machines cannot reach it. The ESP32 build will serve the same page and
 * API with esp_http_server.
 *
 *   GET  /             the page
 *   GET  /api/config   settings, without the token
 *   POST /api/config   change settings (JSON body, application/json)
 *   GET  /api/status   last Home Assistant results
 */

#ifndef CONFIG_SERVER_H
#define CONFIG_SERVER_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stdint.h>

#define CONFIG_SERVER_PORT 8080

/** Start serving. Call after config_store_init(). @return false if the port is unavailable */
bool config_server_start(uint16_t port);

#ifdef __cplusplus
}
#endif

#endif /* CONFIG_SERVER_H */
