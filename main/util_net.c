#include "util_net.h"
#include <string.h>
#include <lwip/etharp.h>
#include <lwip/ip4_addr.h>

bool util_get_mac_for_ip(uint32_t ip, uint8_t mac_out[6]) {
    ip4_addr_t ipaddr;
    ipaddr.addr = htonl(ip);
    struct eth_addr *eth_ret;
    const ip4_addr_t *ip_ret;
    if (etharp_find_addr(NULL, &ipaddr, &eth_ret, &ip_ret) >= 0) {
        memcpy(mac_out, eth_ret->addr, 6);
        return true;
    }
    return false;
}

int util_hex_to_nibble(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return 10 + (c - 'A');
    if (c >= 'a' && c <= 'f') return 10 + (c - 'a');
    return -1;
}
