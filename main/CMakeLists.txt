idf_component_register(
SRCS
"main.c"
"wifi_ap.c"
"http_server.c"
"client_db.c"
"util_net.c"
INCLUDE_DIRS "."
REQUIRES esp_wifi esp_event esp_netif esp_http_server nvs_flash lwip)
