# 11. Routing, NAT and services

The device UI's Routing and Services pages stay in the ESP32 build. They are
driven by keys (`net.*`, `services.*`), so the core fills the same keys from
lwIP and FreeRTOS and the Angular pages are reused. There is no nftables: lwIP
has no netfilter, so only what lwIP offers is exposed.

Status: **draft**. The firewall rule parser, matcher and apply service are built
and tested on Linux (M2c). Everything else here, and the ESP-IDF names below,
is to be built and checked against v5.4 when M3 starts.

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
| Routes | `net.routes`, `net.ifaces`, `net.iface.active`, `net.dns` (read only) | built from the netif list: address, mask, gateway, default flag; DNS from `esp_netif_get_dns_info` |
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

- A hook on lwIP's IPv4 input (`LWIP_HOOK_IP4_INPUT`, a custom-hook choice in
  ESP-IDF's lwIP options; to be checked on 5.4) sees every received packet. It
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
