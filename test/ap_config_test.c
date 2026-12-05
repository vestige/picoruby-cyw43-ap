#include "../include/picoruby_cyw43_ap.h"

#include <assert.h>
#include <stdio.h>

static uint32_t
parse(const char *string)
{
  uint32_t address = 0;
  assert(picoruby_cyw43_ap_parse_ipv4(string, &address));
  return address;
}

int
main(void)
{
  picoruby_cyw43_ap_config_t config;
  uint32_t ignored;

  picoruby_cyw43_ap_config_default(&config);
  assert(picoruby_cyw43_ap_config_valid(&config));
  assert(config.ipv4_address == parse("192.168.4.1"));
  assert(config.dhcp_start == parse("192.168.4.2"));
  assert(config.lease_count == 4);
  assert(config.lease_time == 86400);

  assert(!picoruby_cyw43_ap_parse_ipv4("", &ignored));
  assert(!picoruby_cyw43_ap_parse_ipv4("10.0.0", &ignored));
  assert(!picoruby_cyw43_ap_parse_ipv4("10.0.0.256", &ignored));
  assert(!picoruby_cyw43_ap_parse_ipv4("10.0.0.1x", &ignored));

  config.ipv4_address = parse("10.0.0.1");
  config.netmask = parse("255.255.255.0");
  config.dhcp_start = parse("10.0.0.10");
  config.lease_count = 8;
  config.router = config.ipv4_address;
  config.dns_enabled = true;
  config.dns = parse("1.1.1.1");
  assert(picoruby_cyw43_ap_config_valid(&config));

  config.netmask = parse("255.0.255.0");
  assert(!picoruby_cyw43_ap_config_valid(&config));
  config.netmask = parse("255.255.255.0");

  config.dhcp_start = parse("10.0.1.10");
  assert(!picoruby_cyw43_ap_config_valid(&config));
  config.dhcp_start = parse("10.0.0.0");
  assert(!picoruby_cyw43_ap_config_valid(&config));
  config.dhcp_start = parse("10.0.0.255");
  assert(!picoruby_cyw43_ap_config_valid(&config));

  config.dhcp_start = parse("10.0.0.1");
  assert(!picoruby_cyw43_ap_config_valid(&config));
  config.dhcp_start = parse("10.0.0.250");
  config.lease_count = 8;
  assert(!picoruby_cyw43_ap_config_valid(&config));
  config.dhcp_start = parse("10.0.0.10");
  config.lease_count = PICORUBY_CYW43_AP_MAX_LEASES + 1;
  assert(!picoruby_cyw43_ap_config_valid(&config));

  puts("ap_config_test: ok");
  return 0;
}
