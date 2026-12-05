#include "../../include/picoruby_cyw43_ap.h"
#include "ap_dhcp_server.h"

#include <limits.h>
#include <string.h>

#include "pico/cyw43_arch.h"
#include "lwip/netif.h"

#define PICORUBY_CYW43_AP_MAX_SSID_LEN 32
#define PICORUBY_CYW43_AP_MIN_PASSWORD_LEN 8
#define PICORUBY_CYW43_AP_MAX_PASSWORD_LEN 63

bool
picoruby_cyw43_ap_driver_initialized(void)
{
  return cyw43_is_initialized(&cyw43_state);
}

bool
picoruby_cyw43_ap_active(void)
{
  return picoruby_cyw43_ap_driver_initialized() &&
         (cyw43_state.itf_state & (1u << CYW43_ITF_AP)) != 0;
}

int
picoruby_cyw43_ap_default_auth(void)
{
  return CYW43_AUTH_WPA2_AES_PSK;
}

bool
picoruby_cyw43_ap_enable(const char *ssid, const char *password, uint32_t auth)
{
  picoruby_cyw43_ap_config_t config;

  picoruby_cyw43_ap_config_default(&config);
  return picoruby_cyw43_ap_enable_with_config(ssid, password, auth, &config);
}

bool
picoruby_cyw43_ap_enable_with_config(
  const char *ssid,
  const char *password,
  uint32_t auth,
  const picoruby_cyw43_ap_config_t *config
)
{
  size_t ssid_len = ssid ? strlen(ssid) : 0;
  size_t password_len = password ? strlen(password) : 0;

  if (!picoruby_cyw43_ap_driver_initialized() || picoruby_cyw43_ap_active() ||
      !picoruby_cyw43_ap_config_valid(config)) {
    return false;
  }
  if (ssid_len == 0 || PICORUBY_CYW43_AP_MAX_SSID_LEN < ssid_len ||
      password_len < PICORUBY_CYW43_AP_MIN_PASSWORD_LEN ||
      PICORUBY_CYW43_AP_MAX_PASSWORD_LEN < password_len) {
    return false;
  }

  cyw43_arch_enable_ap_mode(ssid, password, auth);
  if (picoruby_cyw43_ap_active()) {
    ip4_addr_t address;
    ip4_addr_t netmask;
    ip4_addr_t gateway;

    address.addr = lwip_htonl(config->ipv4_address);
    netmask.addr = lwip_htonl(config->netmask);
    gateway.addr = config->router_enabled ? lwip_htonl(config->router) : 0;
    cyw43_arch_lwip_begin();
    netif_set_addr(&cyw43_state.netif[CYW43_ITF_AP], &address, &netmask, &gateway);
    cyw43_arch_lwip_end();
  }
  if (!picoruby_cyw43_ap_active() || !picoruby_cyw43_ap_dhcp_server_start(config)) {
    picoruby_cyw43_ap_dhcp_server_stop();
    if (picoruby_cyw43_ap_active()) {
      cyw43_arch_disable_ap_mode();
    }
    return false;
  }
  return true;
}

bool
picoruby_cyw43_ap_disable(void)
{
  bool was_active;

  if (!picoruby_cyw43_ap_driver_initialized()) {
    return false;
  }
  was_active = picoruby_cyw43_ap_active();
  picoruby_cyw43_ap_dhcp_server_stop();
  if (was_active) {
    cyw43_arch_disable_ap_mode();
  }
  return was_active;
}

void
picoruby_cyw43_ap_prepare_deinit(void)
{
  if (picoruby_cyw43_ap_driver_initialized()) {
    picoruby_cyw43_ap_disable();
  }
}

const char *
picoruby_cyw43_ap_ssid(char *buf, size_t buflen)
{
  size_t ssid_len = 0;
  const uint8_t *ssid = NULL;

  if (!picoruby_cyw43_ap_active() || buflen == 0) {
    return NULL;
  }
  cyw43_wifi_ap_get_ssid(&cyw43_state, &ssid_len, &ssid);
  if (!ssid || ssid_len == 0) {
    return NULL;
  }

  size_t copy_len = ssid_len < (buflen - 1) ? ssid_len : (buflen - 1);
  memcpy(buf, ssid, copy_len);
  buf[copy_len] = '\0';
  return buf;
}

static const char *
picoruby_cyw43_ap_ipv4_value(bool netmask, char *buf, size_t buflen)
{
  const char *result = NULL;

  if (!picoruby_cyw43_ap_active()) {
    return NULL;
  }

  cyw43_arch_lwip_begin();
  const ip4_addr_t *value = netmask
    ? netif_ip4_netmask(&cyw43_state.netif[CYW43_ITF_AP])
    : netif_ip4_addr(&cyw43_state.netif[CYW43_ITF_AP]);
  if (value && value->addr != 0) {
    result = ipaddr_ntoa_r(value, buf, buflen);
  }
  cyw43_arch_lwip_end();
  return result;
}

const char *
picoruby_cyw43_ap_ipv4_address(char *buf, size_t buflen)
{
  return picoruby_cyw43_ap_ipv4_value(false, buf, buflen);
}

const char *
picoruby_cyw43_ap_ipv4_netmask(char *buf, size_t buflen)
{
  return picoruby_cyw43_ap_ipv4_value(true, buf, buflen);
}

size_t
picoruby_cyw43_ap_max_stations(void)
{
  int count = 0;

  if (picoruby_cyw43_ap_active()) {
    cyw43_wifi_ap_get_max_stas(&cyw43_state, &count);
  }
  return count > 0 ? (size_t)count : 0;
}

size_t
picoruby_cyw43_ap_stations(
  uint8_t macs[][PICORUBY_CYW43_AP_MAC_LEN],
  size_t capacity
)
{
  int count;

  if (!picoruby_cyw43_ap_active() || !macs || capacity == 0) {
    return 0;
  }
  count = capacity > INT_MAX ? INT_MAX : (int)capacity;
  cyw43_wifi_ap_get_stas(&cyw43_state, &count, &macs[0][0]);
  return count > 0 ? (size_t)count : 0;
}

size_t
picoruby_cyw43_ap_leases(picoruby_cyw43_ap_lease_t *leases, size_t capacity)
{
  size_t count;

  if (!picoruby_cyw43_ap_active() || !leases || capacity == 0) {
    return 0;
  }
  cyw43_arch_lwip_begin();
  count = picoruby_cyw43_ap_dhcp_server_leases(leases, capacity);
  cyw43_arch_lwip_end();
  return count;
}
