# Relay probe: one TLS connection while registered

Raw data for the figures in [21](../../21-remote-ui-relay-spec.md).

## Setup

| Item | Value |
|---|---|
| Date | 2026-12-30 |
| Board | ESP32-S3 (N16R8), router mode on |
| Firmware | `main` after #621 plus [probe.diff](probe.diff), built as 0.2-29.323.142.7 |
| Server | the cloud behind Caddy, certificate verified with the IDF bundle |
| Load | GET of a 1.4 KB file every 30 s on one connection |
| Phases | 6 samples baseline, 20 held, 2 after closing |
| Link | weak: signal -87 to -88 dBm at boots earlier that day; not read during the run |

The probe is a temporary patch, never merged. It names the server
`<cloud host>`: set your own before building.

## Request time

first 2848 ms (with handshake); the other 19: minimum 91, median 177, maximum 384 ms.

## Samples

KB is 1024 bytes. Counters are since boot. The raw lines are in
[samples.log](samples.log).

| t, s | Phase | Request | Time, ms | Free internal, KB | Lowest, KB | Largest block, KB | LwM2M updates | DM rx / tx |
|---|---|---|---|---|---|---|---|---|
| 30 | baseline | - | - | 173 | 163 | 76 | 0 | 4 / 2 |
| 60 | baseline | - | - | 173 | 157 | 78 | 0 | 13 / 10 |
| 90 | baseline | - | - | 172 | 155 | 76 | 1 | 27 / 21 |
| 120 | baseline | - | - | 173 | 155 | 76 | 1 | 36 / 29 |
| 150 | baseline | - | - | 173 | 155 | 76 | 2 | 49 / 39 |
| 180 | baseline | - | - | 172 | 155 | 76 | 2 | 58 / 47 |
| 183 | held | 1 | 2848 | 149 | 145 | 52 | 2 | 58 / 47 |
| 213 | held | 2 | 113 | 159 | 142 | 63 | 3 | 79 / 65 |
| 244 | held | 3 | 149 | 159 | 142 | 62 | 3 | 81 / 66 |
| 274 | held | 4 | 94 | 159 | 142 | 63 | 4 | 95 / 77 |
| 304 | held | 5 | 172 | 159 | 142 | 64 | 4 | 104 / 85 |
| 334 | held | 6 | 192 | 159 | 142 | 62 | 5 | 118 / 96 |
| 365 | held | 7 | 384 | 159 | 142 | 62 | 5 | 128 / 105 |
| 395 | held | 8 | 91 | 159 | 142 | 62 | 6 | 141 / 115 |
| 425 | held | 9 | 185 | 159 | 142 | 63 | 6 | 150 / 123 |
| 455 | held | 10 | 185 | 159 | 142 | 64 | 7 | 165 / 135 |
| 485 | held | 11 | 190 | 159 | 142 | 64 | 7 | 175 / 144 |
| 515 | held | 12 | 177 | 159 | 141 | 62 | 8 | 189 / 155 |
| 546 | held | 13 | 295 | 158 | 141 | 64 | 8 | 199 / 164 |
| 576 | held | 14 | 184 | 159 | 141 | 60 | 9 | 212 / 174 |
| 606 | held | 15 | 180 | 159 | 141 | 64 | 9 | 222 / 183 |
| 636 | held | 16 | 185 | 159 | 141 | 64 | 10 | 236 / 194 |
| 667 | held | 17 | 132 | 159 | 141 | 63 | 10 | 246 / 203 |
| 697 | held | 18 | 138 | 158 | 141 | 62 | 11 | 262 / 216 |
| 727 | held | 19 | 126 | 158 | 141 | 61 | 11 | 271 / 224 |
| 757 | held | 20 | 146 | 159 | 141 | 62 | 12 | 291 / 241 |
| 817 | after | - | - | 171 | 141 | 68 | 13 | 330 / 276 |
| 847 | after | - | - | 171 | 141 | 68 | 13 | 341 / 286 |

## Link quality the same day

Pings from a computer on the home network, before the run, at different times:

| Lost | Average reply |
|---|---|
| 85% | 142 ms |
| 70% | 204 ms |
| 0% | 98 ms |
| 30% | 1166 ms |

A ping of the router, taken once beside the 70% run, lost none. The link was
not measured during the probe. All figures are from one run on one board.
