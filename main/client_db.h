#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void cdb_on_sta_connected(const uint8_t mac[6]);
void cdb_on_sta_disconnected(const uint8_t mac[6]);
void cdb_on_sta_ip(uint32_t ip_hostorder);                    
void cdb_on_http_registration(uint32_t ip, const uint8_t *mac, const char *hostname);

#ifdef __cplusplus
}
#endif
