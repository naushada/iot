# 11. Routing, NAT and services

The device UI's Routing and Services pages stay in the ESP32 build. They are
driven by keys (`net.*`, `services.*`), so the core fills the same keys from
lwIP and FreeRTOS and the Angular pages are reused. There is no nftables: lwIP
has no netfilter, so only what lwIP offers is exposed.

Status: **draft**. ESP-IDF names below are to be checked against v5.4 when M3
starts. Nothing here is built.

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
| Firewall Rules | none in version 1 | tab hidden |

- **NAT** is lwIP NAPT: `CONFIG_LWIP_IP_FORWARD` and `CONFIG_LWIP_IPV4_NAPT`,
  switched on the uplink with `esp_netif_napt_enable`. It is on only when
  `services.net.router.enable` is true and a second interface exists to share
  (the device's own access point, or Ethernet).
- **Static routes** are not offered: lwIP routes by netif subnet and one default.
- **Table size:** NAPT entries and port maps use RAM. The limit is a config
  value; the M3 measurement decides the default.

## Firewall (not in version 1)

lwIP has no packet filter. A small one is possible through the input and route
hooks (`LWIP_HOOK_IP4_INPUT`), with our own rule list: allow or deny by
protocol, address and port. It would be our code and its own syntax, not
nftables, so `net.custom.rules` (nft text on Linux) cannot be reused as is.
Decision wanted before it is scheduled (Q7).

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
