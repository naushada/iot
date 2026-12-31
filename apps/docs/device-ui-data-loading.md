# Device UI: data loading, and a review against it

The rules are in [`.claude/skills/iot-ui/SKILL.md`](../../.claude/skills/iot-ui/SKILL.md).

## Review, 2026-12-31
Every HTTP read and timer in `iot-ui/src` was searched for. The review is of the
code; nothing was measured on a board.

Changed with this review:

| Page | Before | Now |
|---|---|---|
| System | `GET` on every click, blank on failure | fetched at sign-in, kept; loading and retry |
| Users | `GET` on every click | cached list at once, updated behind; retry |
| Software (ESP32) | `GET` every 2 s while open | 2 s during an update, else 30 s; cached; retry |

Still to do, most costly first (ESP32 menus):

| Page | Finding |
|---|---|
| Vehicle | `dbGet` every 2 s while open (`timer(0, 2000)`), requests can be cancelled by the next tick on a slow link. Move to `/status` or a version key. |
| LAN | own `dbGet` on open; paint from the cache first. |
| Logs | `GET /api/v1/log` for the whole log; check how often it repeats on the board. |
| Software (Linux) | two `dbGet` calls on open for version and boot keys. |

Pages the ESP32 hides, with the same pattern: Containers (`setInterval`, 2 s),
MQTT and DDNS (own `dbGet` on open).

Kept on purpose: LwM2M reads its PSK keys itself and Wi-Fi scan reads
`wifi.scan.results` itself; neither belongs in the cache.

A limit of the cache: if the cloud updates the firmware while the UI stays open,
System shows the old figures until the page is reloaded.
