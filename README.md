# picoruby-cyw43-ap

A third-party PicoRuby mrbgem providing a DHCP-backed Wi-Fi access point for
Raspberry Pi Pico W and Pico 2 W. It depends on `picoruby-cyw43` and uses public
Pico SDK interfaces; no PicoRuby core patch is required. The gem provides AP
and DHCP functionality, not an HTTP server.

[日本語版 README](README_ja.md)

## Install in R2P2

Place this repository beside the PicoRuby repository. In the PicoRuby checkout,
make it visible to R2P2's current CMake source discovery with an untracked
symlink:

```sh
cd /path/to/picoruby
ln -s ../../picoruby-cyw43-ap mrbgems/picoruby-cyw43-ap
```

Add the gem to the chosen R2P2 build configuration:

```ruby
conf.gem gemdir: "#{MRUBY_ROOT}/mrbgems/picoruby-cyw43-ap"
```

The mrbgem dependency loads `picoruby-cyw43` at build time. At runtime, require
both components in this order:

```ruby
require "cyw43"
require "cyw43/ap"
```

Example build commands:

```sh
R2P2_NO_SHARED_ALLOC=1 rake r2p2:femtoruby:pico_w:prod
rake r2p2:femtoruby:pico2_w:prod
rake r2p2:picoruby:pico2_w:prod
```

The Pico W full configuration may exceed RP2040 RAM with the default shared
allocator. The first command uses the low-memory configuration verified at
link time.

## Basic usage

```ruby
require "cyw43"
require "cyw43/ap"

CYW43.init("JP")
raise "AP start failed" unless CYW43::AP.enable("PicoRuby-AP", "12345678")

puts CYW43::AP.active?
puts CYW43::AP.ssid
puts CYW43::AP.ipv4_address
puts CYW43::AP.ipv4_netmask
puts CYW43::AP.client_count
CYW43::AP.stations.each { |mac| puts mac }
CYW43::AP.leases.each { |lease| p lease }

CYW43::AP.disable
```

To configure the AP network and DHCP server together, pass a configuration
Hash as the third argument (or as the fourth argument after `auth`):

```ruby
CYW43::AP.enable(
  "PicoRuby-AP",
  "12345678",
  {
    ipv4_address: "10.0.0.1",
    netmask: "255.255.255.0",
    dhcp_start: "10.0.0.10",
    lease_count: 8,
    lease_time: 3600,
    router: "10.0.0.1",
    dns: "1.1.1.1"
  }
)
```

Use your own SSID and password. The password must be 8–63 bytes; the SSID must
be 1–32 bytes. WPA2/AES PSK is the default authentication mode; a Pico SDK
authentication value can be passed as the third argument. The DHCP server
offers four client addresses (host numbers 2–5). With the Pico SDK default
network, the AP is `192.168.4.1` and leases are `192.168.4.2`–`192.168.4.5`.

## Examples

- [Minimal HTTP server](example/pico_w_ap_http_server.rb): plain-text response
  to a browser connected to the AP.
- [AP Pico Timer](example/pico_w_ap_timer.rb): feasibility example with Set,
  Start, Stop, Reset, expiry, and manual status refresh. Its implementation is
  split under [`example/pico_w_ap_timer/`](example/pico_w_ap_timer/) into timer
  state, LED, HTTP, and application-control components; the entry point only
  starts the application. Connect GP15 to a 330-ohm resistor, the resistor to
  the LED anode, and the LED cathode to GND. The LED stays lit after expiry
  until LED Off, Reset, or the next start. Stop preserves the remaining time;
  the same action is labeled Restart while running, Resume while paused, and
  Start otherwise. Restart, Set, Reset followed by Start, and Start after
  expiry begin from the saved duration. Connect a normally open push button
  between GP16 and GND. One press stops a running timer, resumes a paused
  timer, turns off a lit expiry LED, or starts an otherwise stopped timer.
  The browser polls the Pico for timer, remaining-time, and expiry-LED state,
  so physical button actions appear automatically. It retries after a lost
  connection and resynchronizes from the Pico after reconnecting.
- [Concurrent HTTP diagnostic](example/pico_w_ap_http_concurrent_test.rb):
  browser-driven request test, not a production server.

The HTTP examples also require `picoruby-socket` in the build configuration and
`require "socket"` at runtime. Their SSIDs and passwords are public sample
values; do not commit real credentials. Each example closes its sockets and
disables the AP when it exits. The Timer example's behavior and cleanup were
verified on Pico 2 W with mruby/c using a precompiled `.mrb`; Pico W and mruby
hardware behavior are not yet verified. The example's [host smoke test](example/pico_w_ap_timer_host_smoke.rb)
runs under CRuby and PicoRuby host. The external GP15 LED behavior, including
unattended expiry, LED Off, Reset, rearming, and Ctrl-C cleanup, was verified
on Pico 2 W with mruby/c.

To transfer the Timer to a Pico, compile the components in dependency order
and the entry point last, producing one `.mrb`:

```sh
PICORUBY_ROOT=/path/to/picoruby
"$PICORUBY_ROOT/build/host/bin/mrbc" -o pico_w_ap_timer.mrb \
  example/pico_w_ap_timer/state.rb \
  example/pico_w_ap_timer/status_led.rb \
  example/pico_w_ap_timer/expiry_led.rb \
  example/pico_w_ap_timer/control.rb \
  example/pico_w_ap_timer/button.rb \
  example/pico_w_ap_timer/http.rb \
  example/pico_w_ap_timer/app.rb \
  example/pico_w_ap_timer.rb
```

### Starting the Timer automatically

Transfer the generated `pico_w_ap_timer.mrb` to the Pico as `/home/app.mrb`.
R2P2 will then start the Timer automatically on each normal boot. Because
`/home/app.mrb` takes precedence over `/home/app.rb`, preserve any existing
application before installing it. Unplug and reconnect USB to start the AP
without another shell command.

Ctrl+C closes the HTTP socket, disables the AP, turns off the onboard status
LED and GP15 expiry LED, and returns to the shell. To disable autostart, rename
`/home/app.mrb` from the shell and reboot. If the startup application prevents
shell access, press `s` during the startup prompt to skip `/etc/init.d/r2p2`.
An unexpectedly inactive AP follows the same cleanup path and returns to the
shell; the next normal reboot starts the Timer again.

Issue #42 is postponed, so this configuration has no PWM output. When the
buzzer is added, its PWM cleanup must cover both Ctrl+C and abnormal exit.

## API

- `CYW43::AP.enable(ssid, password, auth = WPA2_AES_PSK, config = nil) -> bool`
- `CYW43::AP.disable -> bool`
- `CYW43::AP.active? -> bool`
- `CYW43::AP.ssid -> String | nil`
- `CYW43::AP.ipv4_address -> String | nil`
- `CYW43::AP.ipv4_netmask -> String | nil`
- `CYW43::AP.client_count -> Integer`
- `CYW43::AP.stations -> Array<String>`
- `CYW43::AP.leases -> Array<Hash>`

`client_count` and `stations` report stations currently associated with the AP,
using the Pico SDK. Each `stations` entry is a lowercase MAC address such as
`"aa:bb:cc:dd:ee:ff"`. They return zero and an empty array while the AP is
inactive or no station is associated.

`leases` contains only unexpired leases ACKed by this gem's DHCP server. Each
Hash has `:mac_address`, `:ipv4_address`, and `:remaining_seconds`. A pending
DHCP OFFER is not included, so an associated station may appear in `stations`
before it appears in `leases`. DHCP RELEASE, expiry, AP shutdown, and AP restart
remove the corresponding information. Arrays, strings, and Hashes returned by
these APIs are copies and cannot modify the internal tables.

The optional configuration Hash must be enclosed in `{}` for mruby/c
compatibility. It accepts `:ipv4_address`, `:netmask`,
`:dhcp_start`, `:lease_count`, `:lease_time`, `:router`, and `:dns`. Omitted
values keep the defaults below; when `:ipv4_address` is changed and `:router`
is omitted, the router defaults to the new AP address.

- AP address: `192.168.4.1`
- Netmask: `255.255.255.0`
- DHCP range: four addresses beginning at `192.168.4.2`
- Lease time: 86400 seconds (24 hours)
- Router option: the AP address
- DNS option: omitted

`lease_count` must be between 1 and 16. The netmask must be contiguous, and the
AP address and every leased address must be usable addresses in the same
subnet. Network, broadcast, AP, out-of-subnet, overlapping, and overflowing
ranges are rejected. Invalid configuration returns `false` without starting
the AP. The DNS option only tells clients which DNS server to use; this gem does
not implement a DNS server or forwarding.

For migration from PicoRuby PR #489, aliases under `CYW43::AP` are available:
`enable_ap_mode`, `disable_ap_mode`, `ap_active?`, `ap_ssid`,
`ap_ipv4_address`, and `ap_ipv4_netmask`. This gem adds no methods to the
top-level `CYW43` class.

## Validation and limitations

Compilation and linking were verified for Pico 2 W with mruby/c and mruby, and
Pico W with mruby/c. AP, DHCP, shutdown, re-enable, forced-init cleanup, and
STA-only regression were verified on Pico 2 W with mruby/c. Other board/VM
combinations have not been verified on hardware. Detailed test history and
follow-up socket/Core issues are in [TODO.md](TODO.md) and the linked Issues;
the HTTP examples are not part of the gem's AP/DHCP implementation.

The gem supports one AP interface and up to 16 DHCP leases. It does not provide
DNS service, NAT, captive portal, or a built-in HTTP server. STA remains owned
by `picoruby-cyw43`.

`CYW43::AP.disable` releases the DHCP UDP PCB and leases before disabling the
AP. The mruby finalizer and `CYW43.init(force: true)` cleanup path also stop
AP/DHCP. Native applications that deinitialize Pico SDK directly must call
`picoruby_cyw43_ap_prepare_deinit()` first.

## License and attribution

MIT License; see [LICENSE](LICENSE).
`ports/rp2040/ap_dhcp_server.c` is adapted from TinyUSB networking helpers
and retains Sergey Fetisov's copyright and MIT notice from PicoRuby PR #489.
