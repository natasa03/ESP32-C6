#include "http_server.h"

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>

#include <lwip/sockets.h>
#include <lwip/inet.h>
#include <errno.h>

#include "esp_http_server.h"
#include "esp_log.h"

#include "client_db.h"
#include "util_net.h"

static const char *TAG = "HTTP";

static esp_err_t root_get(httpd_req_t *req);
static esp_err_t register_post(httpd_req_t *req);

static const char PAGE[] =
    "<!doctype html><html><head><meta charset=\"utf-8\">"
    "<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">"
    "<title>ESP Portal</title></head><body>"
    "<h2>Unesite hostname ovog uređaja</h2>"
    "<form method=\"POST\" action=\"/register\">"
    "<input name=\"hostname\" required placeholder=\"npr. laptop-marina\">"
    "<button type=\"submit\">Sačuvaj</button></form>"
    "<p>IP i MAC će biti upisani automatski.</p>"
    "</body></html>";

static esp_err_t root_get(httpd_req_t *req) {
    httpd_resp_set_type(req, "text/html; charset=utf-8");
    return httpd_resp_send(req, PAGE, HTTPD_RESP_USE_STRLEN);
}

static esp_err_t register_post(httpd_req_t *req) {
    char body[160];
    int n = 0, r;
    while (n < req->content_len &&
           (r = httpd_req_recv(req, body + n, sizeof(body) - 1 - n)) > 0) {
        n += r;
    }
    body[n] = '\0';

    char hostname[80] = {0};
    const char *k = "hostname=";
    char *p = strstr(body, k);
    if (p) {
        p += strlen(k);
        strncpy(hostname, p, sizeof(hostname) - 1);
    }

    
    uint32_t ip_host = 0;
    int sock = httpd_req_to_sockfd(req);
    if (sock >= 0) {
        struct sockaddr_storage sa;
        socklen_t len = sizeof(sa);
        if (getpeername(sock, (struct sockaddr *)&sa, &len) == 0 && sa.ss_family == AF_INET) {
            struct sockaddr_in *a4 = (struct sockaddr_in *)&sa;
            ip_host = (uint32_t)ntohl(a4->sin_addr.s_addr);
        } else {
            ESP_LOGW(TAG, "getpeername failed or not AF_INET (errno=%d)", errno);
        }
    } else {
        ESP_LOGW(TAG, "invalid socket fd from httpd_req_to_sockfd");
    }

    uint8_t mac[6];
    bool have_mac = util_get_mac_for_ip(ip_host, mac);

    cdb_on_http_registration(ip_host, have_mac ? mac : NULL,
                             hostname[0] ? hostname : NULL);

    char resp[128];
    snprintf(resp, sizeof(resp), "OK. Hostname: %s",
             hostname[0] ? hostname : "(nije poslat)");
    httpd_resp_set_type(req, "text/plain; charset=utf-8");
    return httpd_resp_send(req, resp, HTTPD_RESP_USE_STRLEN);
}

void http_server_start(void) {
    httpd_config_t cfg = HTTPD_DEFAULT_CONFIG();
    cfg.lru_purge_enable = true;
    cfg.server_port = 80;

    httpd_handle_t srv = NULL;
    if (httpd_start(&srv, &cfg) == ESP_OK) {
        httpd_uri_t root = {
            .uri = "/",
            .method = HTTP_GET,
            .handler = root_get,
        };
        httpd_uri_t reg = {
            .uri = "/register",
            .method = HTTP_POST,
            .handler = register_post,
        };
        httpd_register_uri_handler(srv, &root);
        httpd_register_uri_handler(srv, &reg);
        ESP_LOGI(TAG, "HTTP server na portu %d", cfg.server_port);
    } else {
        ESP_LOGE(TAG, "Neuspešno pokretanje HTTP servera");
    }
}
