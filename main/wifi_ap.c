#include <string.h>
#include <lwip/inet.h>                
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "nvs_flash.h"
#include "esp_log.h"

#include "client_db.h"                 

static const char *TAG = "WiFiAP";

#ifndef IP_EVENT_AP_STAIPASSIGNED
#define IP_EVENT_AP_STAIPASSIGNED 2
#endif


static void wifi_event_handler(void *arg, esp_event_base_t base, int32_t id, void *data);
static void ip_event_handler  (void *arg, esp_event_base_t base, int32_t id, void *data);

static void ip_event_handler(void *arg, esp_event_base_t base, int32_t id, void *data) {
    if (base != IP_EVENT) return;

#ifdef IP_EVENT_ASSIGNED_IP_TO_CLIENT
    if (id == IP_EVENT_ASSIGNED_IP_TO_CLIENT) {
        ip_event_assigned_ip_to_client_t *e = (ip_event_assigned_ip_to_client_t *)data;
        ESP_LOGI(TAG, "DHCP assigned IP to client: " IPSTR, IP2STR(&e->ip));
        cdb_on_sta_ip(ntohl(e->ip.addr));   
        return;
    }
#endif

    if (id == IP_EVENT_AP_STAIPASSIGNED) {
        ip_event_ap_staipassigned_t *e = (ip_event_ap_staipassigned_t *)data; 
        ESP_LOGI(TAG, "DHCP assigned IP to client: " IPSTR, IP2STR(&e->ip));
        cdb_on_sta_ip(ntohl(e->ip.addr));   
        return;
    }

    ESP_LOGW(TAG, "Unhandled IP event id=%" PRId32, id);
}


static void wifi_event_handler(void *arg, esp_event_base_t base, int32_t id, void *data) {
    if (base != WIFI_EVENT) return;

    switch (id) {
        case WIFI_EVENT_AP_STACONNECTED: {
            wifi_event_ap_staconnected_t *e = (wifi_event_ap_staconnected_t *)data;
            ESP_LOGI(TAG, "STA connect: %02x:%02x:%02x:%02x:%02x:%02x",
                     e->mac[0], e->mac[1], e->mac[2], e->mac[3], e->mac[4], e->mac[5]);
            break;
        }
        case WIFI_EVENT_AP_STADISCONNECTED: {
            wifi_event_ap_stadisconnected_t *e = (wifi_event_ap_stadisconnected_t *)data;
            ESP_LOGI(TAG, "STA disconnect: %02x:%02x:%02x:%02x:%02x:%02x",
                     e->mac[0], e->mac[1], e->mac[2], e->mac[3], e->mac[4], e->mac[5]);
            break;
        }
        default:
            ESP_LOGD(TAG, "WIFI_EVENT id=%" PRId32, id);
            break;
    }
}


void wifi_ap_init(void) {
    ESP_ERROR_CHECK(nvs_flash_init());
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    (void)esp_netif_create_default_wifi_ap();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    ESP_ERROR_CHECK(esp_event_handler_instance_register(
        WIFI_EVENT, ESP_EVENT_ANY_ID, &wifi_event_handler, NULL, NULL));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(
        IP_EVENT,   ESP_EVENT_ANY_ID, &ip_event_handler,   NULL, NULL));

    wifi_config_t ap_cfg = { 0 };
    strlcpy((char *)ap_cfg.ap.ssid,     "ESP32C6_AP",   sizeof(ap_cfg.ap.ssid));
    strlcpy((char *)ap_cfg.ap.password, "esp32c6pass",  sizeof(ap_cfg.ap.password));
    ap_cfg.ap.ssid_len       = strlen((char *)ap_cfg.ap.ssid);
    ap_cfg.ap.channel        = 6;
    ap_cfg.ap.max_connection = 4;
    ap_cfg.ap.authmode       = WIFI_AUTH_WPA_WPA2_PSK;

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &ap_cfg));
    ESP_ERROR_CHECK(esp_wifi_start());

    ESP_LOGI(TAG, "SoftAP started: SSID=%s pass=%s",
             ap_cfg.ap.ssid, ap_cfg.ap.password);
}
