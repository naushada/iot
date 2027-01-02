# 11. Routing, NAT and services

The device UI's Routing and Services pages stay in the ESP32 build. They are
driven by keys (`net.*`, `services.*`), so the core fills the same keys from
lwIP and FreeRTOS and the Angular pages are reused. There is no nftables: lwIP
has no netfilter, so only what lwIP offers is exposed.

Status: **built** (M2c, M3d): the drop rules and NAT are verified on the DevKit,
the port forward is not yet. Current status is in the [index](README.md#status).

## Services (FreeRTOS tasks)

One FreeRTOS task, or small group, is one service. Every service publishes
`services.<name>.state`, the same key the Linux daemons use, so the page lists
it without changes.

| Service | Task |
|---|---|
| `httpd` | web server |
| `lwm2m_client` | core: bootstrap, registration, Send |
| `wifi_client` | Wi-Fi station |
| `cellular` | CAL and modem |
| `net_router` | NAT, port forwards, interface priority |
| `vehicle` | CAN / OBD-II (M6) |

| UI column | Source |
|---|---|
| State | task state: running, parked (disabled), failed |
| CPU | run-time stats per task (needs `CONFIG_FREERTOS_GENERATE_RUN_TIME_STATS`) |
| Memory | stack size minus `uxTaskGetStackHighWaterMark`, plus the heap the module reports |
| FDs, Threads | not meaningful; shown as "—" |
| Uptime | since the task last started |
| Enabled | `services.<name>.enable`; the task parks itself (a **service gate**, as the Linux daemons do) when it goes false |
| Restart | disable, 2 s, enable. There is no process to restart |

- Every service except `httpd` has a gate, so the UI offers the Enabled switch
  for them (`environment.gatedServices`). `httpd` serves this page, so it has no
  gate and shows "—", as `ds` does on Linux.
- Free heap and the lowest free heap since boot are published as
  `iot.heap.free` and `iot.heap.min`, for the M3 RAM record.

## Routing

| UI page | Data | lwIP mechanism |
|---|---|---|
| Routes | `net.routes`, `net.ifaces`, `net.iface.active`, `net.dns` (read only) | built from the netif list: address, mask, gateway, default flag; DNS from `esp_netif_get_dns_info`; every netif is listed (the access point only while routing), and rows are built in `core/net/routing_view.*` |
| Bearer status | `wifi.*`; later `cell.*` and Ethernet | `PublishUplink` publishes the rows above, then each present bearer's status, active or not; a new bearer adds its publisher with its driver |
| Interface priority (WAN page) | `net.iface.priority` | ESP-IDF default-netif selection by route priority, `esp_netif_set_default_netif` on link changes |
| Port Forward | `net.forward.ports` | `ip_portmap_add` / `ip_portmap_remove` (`CONFIG_LWIP_IPV4_NAPT_PORTMAP`) |
| DNAT Target | `net.lwm2m.target.ip`, `.port` | the destination of those mappings |
| Firewall Rules | `net.custom.rules` | the filter below; `forward` rules use the port maps |

- **NAT** is lwIP NAPT: `CONFIG_LWIP_IP_FORWARD` and `CONFIG_LWIP_IPV4_NAPT`,
  switched on the uplink with `esp_netif_napt_enable`. It is on only when
  `services.net.router.enable` is true and a second interface exists to share
  (the device's own access point, or Ethernet).
- **Static routes** are not offered: lwIP routes by netif subnet and one default.
- **Table size:** NAPT entries and port maps use RAM. The limit is a config
  value; the M3 measurement decides the default.

## NAT in detail (lwIP NAPT)

**Which NAT.** The device does router-style NAT: NAPT, also called PAT. Many
clients share the device's one uplink address and are told apart by a rewritten
source port. It is the same kind of NAT a home router does. It is not CGNAT
(carrier-grade NAT), which an operator runs for thousands of subscribers behind
one shared address. There is no conntrack and no netfilter: lwIP's own module,
`ip4_napt.c`, keeps a small translation table.

**Topology.**

```
 phone / laptop  ---(Wi-Fi AP "iot-<mac>")---  ESP32  ---(Wi-Fi STA, wlan0)---  home router --- internet
   10.20.0.2..                                 10.20.0.1    192.168.1.11          NAT again
```

The station joins the home network and is the uplink. The device's own access
point is the client side, with its own network and a DHCP server (the clients
are handed the uplink's name server). Packets from an AP client to the outside
leave through the station with their source rewritten to the station's address;
replies are translated back. With the home router's NAT behind it this is
**double NAT**: fine for browsing and DNS, unreliable for anything that needs an
inbound connection or NAT traversal.

**Switch and defaults.** `services.net.router.enable` (the key the Linux
router uses; default **off** on the ESP32). On: the Wi-Fi goes from station to
station plus access point, the access point's network interface is created if it
does not exist yet, and NAPT is enabled on it. Off: NAPT is disabled, the port
maps are removed and the access point goes away. The access point is
`iot-<last three bytes of the AP MAC>`; its password is made on first boot,
kept in NVS, never in the UI or the log. Set your own with the password field on the LAN page. Only a board with no Wi-Fi configured at all prints it, once, on the serial console, so a first setup can join. The
access point's network is `10.20.0.0/24`, the device at `10.20.0.1`
(clear of the VPN's `10.9.0.x` and the usual home ranges). The name, key and
address are config keys with their defaults in `schema.lua`, editable on the
LAN page (the access point is the device's LAN side; WAN holds the
uplinks), with its clients (`wifi.ap.clients`, read only): `wifi.ap.ssid` (empty: `iot-<mac>`),
`wifi.ap.psk` (write-only; empty or under 8 characters: the key made on first
boot; it also protects the setup access point, 05) and `wifi.ap.ip` (default `10.20.0.1`; the network is its /24 and the DHCP
pool follows the device). A change applies at once; clients rejoin. The page's Reset to defaults button empties the name and password. An address
that is not private (10/8, 172.16/12, 192.168/16), is a network or broadcast
address, or overlaps the uplink's /24 is refused: the access point stays down and
the reason is logged.

**UI access.** The LAN page sets `http.access` (03) as Web UI access, and asks
for confirmation before a save shuts either side out: the access point's clients
or the uplink.

**Radio.** `wifi.country` (admin, default `01`, world safe mode) is passed to
the driver, which applies that country's limits; channels 1 to 13 are offered
except for `01`, `CA`, `MX`, `TW` and `US` (1 to 11). The driver also follows
the country a joined network advertises. `wifi.tx.power` (admin, 2 to 20 dBm, default 20) caps the
transmit power. There is one radio, so it covers the access point and the
uplink. `wifi.ap.channel` (admin, 0 = automatic, else 1 to 13) sets the access
point's channel while the station is not joined; a joined station's channel
takes precedence. Both apply at once, from the LAN page's Radio section.

**Seeing the connections.** lwIP keeps its NAT table in a `static` array with no
accessor, so the firmware keeps its own table of client flows in the IPv4 input
hook (64 entries; protocol, client, destination, packets, bytes, last packet).
It lists what the clients sent, not lwIP's translated ports, and only the 16
most recent: the list is rebuilt every second, and all 64 ran the ESP32 out of
memory. Routing, NAT tab
shows it, fed by the volatile key `net.nat.flows` through `/status`
(`routing.nat_flows`). TCP flows stay 30 minutes without traffic, others 30
seconds, as an approximation of lwIP's own timeouts.

**Memory.** On the ESP32 DevKit, router mode with busy clients leaves little
RAM. The UI is told to try again while memory is low, but **heavy traffic can
still restart the board**: a status or log reply is assembled whole in RAM.

**Limits** (lwIP defaults in ESP-IDF 5.4, from `lwip_napt.h`):

| Item | Value | Consequence |
|---|---|---|
| Translation table | 512 entries, shared by all clients | `IP_NAPT_MAX`; a client opening many connections can fill it |
| Port maps | 32 | `IP_PORTMAP_MAX`; one per forward rule |
| TCP established | 30 minutes idle | `IP_NAPT_TIMEOUT_MS_TCP` |
| TCP closing | one maximum segment lifetime | `IP_NAPT_TIMEOUT_MS_TCP_DISCON` |
| UDP | **2 seconds** idle | `IP_NAPT_TIMEOUT_MS_UDP`: fine for DNS, short for protocols that send sparse keep-alives |
| ICMP | 2 seconds idle | `IP_NAPT_TIMEOUT_MS_ICMP` |

Also: no application-level helpers (no FTP or SIP rewriting), no hairpinning,
no UPnP or NAT-PMP, IPv4 only, and NAPT works on one interface at a time (the
access point). Inbound traffic from outside is dropped unless a port map exists.

**Port maps.** Each `forward` rule in `net.custom.rules` becomes
`ip_portmap_add(proto, station address, dport, target address, to_port)`, and is
re-made when the station's address changes. It is the same as a home router's
port forward.

**Cost.** About 25 KB of heap with the access point, DHCP server and NAPT
running (free heap 118 KB without, 95 KB with; lowest seen 83 KB) on the DevKit.

**Firewall order.** The drop hook runs on lwIP's IPv4 input, before NAPT
translates anything, so a drop rule sees packets as the sender wrote them.

## Firewall (version 1)

lwIP has no packet filter and nftables does not exist here, so the device runs a
small filter of its own, in a portable engine that is unit-tested on the host.
It uses the **same key and the same page** as the Linux device: `net.custom.rules`,
a JSON array that the Firewall Rules tab already edits.

```json
[{"action":"drop","proto":"tcp","dport":23},
 {"action":"forward","proto":"tcp","dport":8443,"to_ip":"192.168.4.10","to_port":443}]
```

| Field | Meaning |
|---|---|
| `action` | `accept`, `drop`, or `forward` |
| `proto` | `tcp` or `udp` |
| `dport`, `sport` | optional port to match |
| `to_ip`, `to_port` | for `forward` only |

**How it works**

- A hook on lwIP's IPv4 input (`LWIP_HOOK_IP4_INPUT`) sees every received packet.
  ESP-IDF 5.4 has no Kconfig choice for it; it is added with
  `ESP_IDF_LWIP_HOOK_FILENAME` (`ports/esp32/main/lwip_hooks.h`). It
  returns "consumed" for a drop and "continue" otherwise. It runs in the lwIP
  thread, so it never blocks and never allocates.
- Rules are checked in list order; the first match wins; no match means accept.
  The default policy is accept (see "Stateless" below).
- The hook sees packets for the device and packets to be forwarded alike, before
  NAT (like nftables prerouting). A rule therefore matches the destination as the
  sender wrote it. Whether NAPT runs before or after the hook is to be confirmed
  on the board.
- `forward` rules are not filter rules: they become lwIP port maps
  (`ip_portmap_add`), the same as the Port Forward tab.
- There is no output hook in lwIP, so **traffic the device itself sends is not
  filtered**. A `drop` on `sport` therefore never stops the device from
  answering; it stops packets arriving from that source port.
- The engine parses and validates the whole list before using it. A malformed
  list leaves the old rules in force, and `net.state` reads `bad_custom_rules`,
  which the page already shows.
- Counters `net.rules.applied.count` and `net.last.apply.unix` are published, as
  on Linux. The limit is 32 rules.

**Stateless**

lwIP keeps no connection state for filtering. So the filter cannot "accept
replies, drop the rest". With a default of accept, a rule like `drop tcp sport 443`
would also drop the replies of the device's own connections to port 443 (the
cloud link included). The page's hint says so. A default-drop policy needs
connection tracking and is not planned.

**Lockout**

A `drop` on the web server's port from the network the admin is using locks the
admin out. Two protections:

1. Rules for the web port and the LwM2M server ports are refused when saved
   (error shown in the page), so the device cannot cut its own management or
   cloud link by a typo.
2. Factory reset (the Advanced page) clears `net.custom.rules`.

Proposed, not decided (Q8): a changed rule list is kept only if the browser asks
for any page within 60 s; otherwise the previous list returns.

## Roles

Same as 03: engineer may change forwards and priority; the enable switch on a
service is an `access = "engineer"` key; viewer reads.

## Test

- **Linux emulation:** the core publishes `services.*` from its own task
  wrappers and `net.*` from a fake netif list, so the pages are testable without
  hardware. The NAT calls sit behind a HAL interface (`hal/net_router.h`) with a
  fake.
- **Board (M3):** NAT with a phone on the device's access point; a port forward
  reaching a test server; heap figures recorded.
