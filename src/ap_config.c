#include "../include/picoruby_cyw43_ap.h"

#include <limits.h>

#define IPV4(a, b, c, d) \
  (((uint32_t)(a) << 24) | ((uint32_t)(b) << 16) | ((uint32_t)(c) << 8) | (uint32_t)(d))

void
picoruby_cyw43_ap_config_default(picoruby_cyw43_ap_config_t *config)
{
  if (!config) {
    return;
  }
  config->ipv4_address = IPV4(192, 168, 4, 1);
  config->netmask = IPV4(255, 255, 255, 0);
  config->dhcp_start = IPV4(192, 168, 4, 2);
  config->lease_count = PICORUBY_CYW43_AP_DEFAULT_LEASES;
  config->lease_time = 24 * 60 * 60;
  config->router = config->ipv4_address;
  config->dns = 0;
  config->router_enabled = true;
  config->dns_enabled = false;
}

bool
picoruby_cyw43_ap_parse_ipv4(const char *string, uint32_t *address)
{
  uint32_t result = 0;

  if (!string || !address) {
    return false;
  }
  for (int octet = 0; octet < 4; octet++) {
    uint32_t value = 0;
    int digits = 0;

    while (*string >= '0' && *string <= '9') {
      value = value * 10 + (uint32_t)(*string++ - '0');
      if (++digits > 3 || value > 255) {
        return false;
      }
    }
    if (digits == 0 || (octet < 3 && *string++ != '.')) {
      return false;
    }
    result = (result << 8) | value;
  }
  if (*string != '\0') {
    return false;
  }
  *address = result;
  return true;
}

static bool
netmask_valid(uint32_t netmask)
{
  uint32_t inverted;

  if (netmask == 0 || netmask == UINT32_MAX) {
    return false;
  }
  inverted = ~netmask;
  return (inverted & (inverted + 1)) == 0;
}

static bool
usable_address(uint32_t address, uint32_t network, uint32_t broadcast)
{
  return address > network && address < broadcast;
}

bool
picoruby_cyw43_ap_config_valid(const picoruby_cyw43_ap_config_t *config)
{
  uint32_t network;
  uint32_t broadcast;
  uint32_t dhcp_end;

  if (!config || !netmask_valid(config->netmask) ||
      config->lease_count == 0 || config->lease_count > PICORUBY_CYW43_AP_MAX_LEASES ||
      config->lease_time == 0) {
    return false;
  }
  network = config->ipv4_address & config->netmask;
  broadcast = network | ~config->netmask;
  if (!usable_address(config->ipv4_address, network, broadcast) ||
      !usable_address(config->dhcp_start, network, broadcast) ||
      config->dhcp_start > UINT32_MAX - (config->lease_count - 1)) {
    return false;
  }
  dhcp_end = config->dhcp_start + config->lease_count - 1;
  if (!usable_address(dhcp_end, network, broadcast) ||
      (config->ipv4_address >= config->dhcp_start && config->ipv4_address <= dhcp_end)) {
    return false;
  }
  if (config->router_enabled &&
      (!usable_address(config->router, network, broadcast) ||
       (config->router >= config->dhcp_start && config->router <= dhcp_end))) {
    return false;
  }
  if (config->dns_enabled && config->dns == 0) {
    return false;
  }
  return true;
}
