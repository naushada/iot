---
name: iot-ui
description: Data-loading architecture and layout rules for the device UI (iot-ui). Use when adding or changing a page, component or HTTP call under iot-ui/.
---

# Device UI (iot-ui)

The device may be an ESP32 behind the relay on weak Wi-Fi, where one small
request can take many seconds and only a few are served at a time. A page must
paint from what the browser already has, and add as little traffic as it can.

## Where a page gets its data
Use the first row that fits. A page does not fetch on every click.

| The data is | Use | Example |
|---|---|---|
| A config data store key | `DataStoreService` cache: add it to `ALL_KEYS`, read with `get`/`observe`, write with `ds.write` | most config pages |
| Live telemetry | the one shared `/status` long-poll: `ds.observeStatus()` | dashboard, route table |
| Anything else (its own endpoint) | a `CachedResource` on `DataStoreService` | System, Users, Software |
| A secret, or large and fast-changing | its own `dbGet`, never cached | PSKs, `wifi.scan.results` |

- One `/status` long-poll for the whole app. Do not open another.
- `CachedResource`: `ensure()` for data that only changes with a reload,
  `refresh()` to show the cache and update it behind. Clear it in
  `clearResources()`, so the next user never sees it.
  To keep it fresh, `poll(delayMs)` times each fetch from the last answer.
- Polling needs a reason. Time the next request from the previous answer
  (`setTimeout`, never `setInterval`), and slow down when nothing is happening.
- A first load shows that it is loading. A failed one says so and offers a
  retry. Never swallow the error and leave the page blank.

## Layout
- A page is `<div class="page">` (24px padding) with an `h3` title.
- Tables are `clr-datagrid`, never `<table>`.
- Forms use the 4-column `.form-grid`; pad short rows with empty cells.
