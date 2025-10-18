#include "client_db.h"
#include "esp_log.h"
#include <string.h>

#include "esp_idf_version.h"
#include "esp_wifi.h"
#include "esp_wifi_ap_get_sta_list.h"
#include <lwip/inet.h>

#if ESP_IDF_VERSION_MAJOR >= 4
  #include "esp_netif.h"
  #define HAVE_NETIF_LIST 1
#else
 
  #include "tcpip_adapter.h"
  #define HAVE_NETIF_LIST 0
#endif

static const char *TAG = "ClientDB";


static uint32_t s_last_ip = 0;

static void print_ip_dot(uint32_t ip) {
    ESP_LOGI(TAG, "    IP: %d.%d.%d.%d",
             (int)((ip>>24)&255), (int)((ip>>16)&255),
             (int)((ip>>8)&255),  (int)(ip&255));
}

void cdb_on_sta_connected(const uint8_t mac[6]) {
    if (!mac) return;
    ESP_LOGI(TAG, "STA connected: %02x:%02x:%02x:%02x:%02x:%02x",
             mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
}

void cdb_on_sta_disconnected(const uint8_t mac[6]) {
    if (!mac) return;
    ESP_LOGI(TAG, "STA disconnected: %02x:%02x:%02x:%02x:%02x:%02x",
             mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
}

void cdb_on_sta_ip(uint32_t ip_hostorder) {
    s_last_ip = ip_hostorder;  
    ESP_LOGI(TAG, "STA got IP (s_last_ip set): %d.%d.%d.%d",
             (s_last_ip>>24)&255, (s_last_ip>>16)&255,
             (s_last_ip>>8)&255,  s_last_ip&255);
}


static uint32_t resolve_ip_from_netif(const uint8_t *mac_hint) {
    wifi_sta_list_t wifi_sta_list = (wifi_sta_list_t){0};
    if (esp_wifi_ap_get_sta_list(&wifi_sta_list) != ESP_OK) {
        return 0;
    }

    wifi_sta_mac_ip_list_t mac_ip_list = (wifi_sta_mac_ip_list_t){0};
    esp_err_t err = esp_wifi_ap_get_sta_list_with_ip(&wifi_sta_list, &mac_ip_list);
    if (err != ESP_OK || mac_ip_list.num <= 0) {
        return 0;
    }

    if (mac_hint) {
        for (int i = 0; i < mac_ip_list.num; i++) {
            if (memcmp(mac_ip_list.sta[i].mac, mac_hint, 6) == 0) {
                return ntohl(mac_ip_list.sta[i].ip.addr); 
            }
        }
    }


    ESP_LOGI(TAG, "resolve: s_last_ip currently: %d.%d.%d.%d",
             (s_last_ip>>24)&255, (s_last_ip>>16)&255,
             (s_last_ip>>8)&255,  s_last_ip&255);
    for (int i = 0; i < mac_ip_list.num; i++) {
        uint32_t host = ntohl(mac_ip_list.sta[i].ip.addr);
        ESP_LOGI(TAG, "resolve: candidate[%d]=%d.%d.%d.%d",
                 i, (host>>24)&255, (host>>16)&255, (host>>8)&255, host&255);
    }


    if (s_last_ip) {
        for (int i = 0; i < mac_ip_list.num; i++) {
            uint32_t host = ntohl(mac_ip_list.sta[i].ip.addr);
            if (host == s_last_ip) {
                ESP_LOGI(TAG, "Match na s_last_ip: %d.%d.%d.%d",
                         (host>>24)&255, (host>>16)&255, (host>>8)&255, host&255);
                return host;
            }
        }
    }


    for (int i = 0; i < mac_ip_list.num; i++) {
        uint32_t host = ntohl(mac_ip_list.sta[i].ip.addr);
        if (host) {
            ESP_LOGW(TAG, "Više STA prisutno, izabran prvi sa validnim IP (indeks=%d)", i);
            return host;
        }
    }

    return 0;
}


void cdb_on_http_registration(uint32_t ip, const uint8_t *mac_opt, const char *hostname) {
    if (ip == 0) {
        ip = resolve_ip_from_netif(mac_opt);
    }

    if (ip == 0 && s_last_ip != 0) {
        ip = s_last_ip;
        ESP_LOGW(TAG, "Koristi se fallback poslednji dodeljen IP (s_last_ip)");
    }


    uint8_t mac_out[6] = {0};
    bool have_mac = false;

    if (mac_opt) {
        memcpy(mac_out, mac_opt, 6);
        have_mac = true;
    } else if (ip != 0) {
        wifi_sta_list_t wifi_sta_list = (wifi_sta_list_t){0};
        wifi_sta_mac_ip_list_t mac_ip_list = (wifi_sta_mac_ip_list_t){0};

        if (esp_wifi_ap_get_sta_list(&wifi_sta_list) == ESP_OK &&
            esp_wifi_ap_get_sta_list_with_ip(&wifi_sta_list, &mac_ip_list) == ESP_OK) {
            for (int i = 0; i < mac_ip_list.num; i++) {
                uint32_t host = ntohl(mac_ip_list.sta[i].ip.addr);
                if (host == ip) {
                    memcpy(mac_out, mac_ip_list.sta[i].mac, 6);
                    have_mac = true;
                    break;
                }
            }
        }
    }

    ESP_LOGI(TAG, "HTTP registration:");
    print_ip_dot(ip);
    ESP_LOGI(TAG, "    Hostname: %s", hostname ? hostname : "(none)");
    if (have_mac) {
        ESP_LOGI(TAG, "    MAC: %02x:%02x:%02x:%02x:%02x:%02x",
                 mac_out[0], mac_out[1], mac_out[2],
                 mac_out[3], mac_out[4], mac_out[5]);
    } else {
        ESP_LOGI(TAG, "    MAC: (unknown)");
    }
}
