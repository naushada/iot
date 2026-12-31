# Device UI: data loading, and a review against it

The rules are in [`.claude/skills/iot-ui/SKILL.md`](../../.claude/skills/iot-ui/SKILL.md).

## Review, 2026-12-31
Every HTTP read and timer in `iot-ui/src` was searched for. The review is of the
code; nothing was measured on a board. It covers the device UI only.

Changed with this review:

| Page | Before | Now |
|---|---|---|
| System | `GET` on every click, blank on failure | fetched at sign-in, kept; loading and retry |
| Users | `GET` on every click | cached list at once, updated behind; retry |
| Software (ESP32) | `GET` every 2 s while open | 2 s during an update, else 30 s; cached; retry |
| Vehicle | `dbGet` every 2 s, a slow one cancelled by the next | 2 s after each answer, 10 s with no data; last values shown at once |
| LAN | own `dbGet` on each open | keys read at sign-in (ESP32), no request on open |

Still to do, most costly first (ESP32 menus):

| Page | Finding |
|---|---|
| Logs | `GET /api/v1/log` for the whole log; check how often it repeats on the board. |
| Software (Linux) | two `dbGet` calls on open for version and boot keys. |

Pages the ESP32 hides, with the same pattern: Containers (`setInterval`, 2 s),
MQTT and DDNS (own `dbGet` on open).

Kept on purpose: LwM2M reads its PSK keys itself and Wi-Fi scan reads
`wifi.scan.results` itself; neither belongs in the cache.

A limit of the cache: if the cloud updates the firmware while the UI stays open,
System shows the old figures until the page is reloaded.
