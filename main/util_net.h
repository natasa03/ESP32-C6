#pragma once
#include <stdint.h>
#include <stdbool.h>

bool util_get_mac_for_ip(uint32_t ip, uint8_t mac_out[6]);
int util_hex_to_nibble(char c);
