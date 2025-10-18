#include "wifi_ap.h"
#include "http_server.h"

void app_main(void) {
    wifi_ap_init();       
    http_server_start();  
}
