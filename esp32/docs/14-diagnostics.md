# Diagnostics: production logs, counters and the debug build

Goal: a problem on a deployed device can be understood from what the production
firmware already keeps, without a special build and without a serial cable.

## Rules for production logs

1. **Say why, not only what.** "disconnected" is not enough; the line carries the
   reason and its code. Examples now: `wifi: disconnected (wrong password or
   handshake failed, code 15)`, `dtls: handshake failed: SSL - The peer notified
   us that the connection is going to be closed (-0x7780)`, `lwm2m: <reason>;
   retrying`.
2. **Every start says why it started**: `boot: reset reason panic (crash)` /
   `brownout (power dip)` / `watchdog` / `power on`. A brownout and a crash look
   alike from outside and are fixed differently.
3. **Every failure is both logged and counted**, so a failure that happened
   while nobody watched is still visible later as a count and a last reason.
4. **Never a secret** in a log line or a counter: no keys, passphrases or
   session secrets, and nothing that lets a captured session be decrypted.
5. A dropped DTLS error used to go to the serial console only; it now reaches the
   Logs page too.

## Counters (`iot.stats`)

One volatile key, a flat JSON object, shown on the Logs page (Diagnostics) and
carried by `/status` as `diag.stats`. Names are `<area>.<what>`; a number is a
counter or a reading, a string is the last reason.

| Name | Kind | Meaning |
|---|---|---|
| `boot.reset_reason` | note | why the device last started |
| `uptime.sec` | reading | seconds since start |
| `heap.free`, `heap.min` | reading | free heap now, lowest since start |
| `stack.core.unused`, `stack.web.unused` | reading | least stack ever free per task |
| `wifi.disconnects` | counter | times the station lost or failed to join |
| `wifi.last_reason`, `wifi.last_reason_code` | note, reading | latest cause |
| `dtls.handshake.ok`, `dtls.handshake.fail` | counter | handshakes |
| `dtls.read.fail`, `dtls.write.fail`, `dtls.setup.fail` | counter | other DTLS errors |
| `dtls.last_error` | note | latest mbedTLS error, text and code |
| `lwm2m.registrations`, `lwm2m.updates`, `lwm2m.failures` | counter | client progress |
| `lwm2m.last_failure` | note | latest reason a bootstrap or registration failed |
| `lwm2m.bs.attempts`, `lwm2m.dm.attempts` | counter | connections tried |
| `lwm2m.bs.handshake.fail`, `lwm2m.dm.handshake.fail` | counter | no DTLS session |
| `lwm2m.bs.ok`, `lwm2m.dm.ok` | counter | bootstraps and registrations completed |
| `lwm2m.bs.timeouts` | counter | session up, bootstrap not finished in 30 s |
| `lwm2m.dm.lost` | counter | DM session ended: refused, unanswered or closed |
| `lwm2m.{bs,dm}.rx`, `.tx` | counter | LwM2M datagrams received and sent (not handshake records) |
| `lwm2m.{bs,dm}.rx.last`, `.tx.last` | note | UTC time of the latest one; `clock not set` before SNTP |
| `http.requests`, `http.unauthorized` | counter | UI/API traffic and rejected sessions |

The table is capped at 96 names and a note at 120 characters, so it cannot grow.
Reading it costs nothing between publishes: it is built once a second.

Not yet: reporting the counters to the cloud (one LwM2M diagnostics object, so
the keys can be sent without renaming), persistence across a reboot (only the
reset reason survives, by being logged at start), HTTP error counts by status.

## mbedTLS's own log

Not offered. It was tried: at the highest level that is safe to show (2) the
output is the receive-timeout poll repeated every second, which fills the
100-line Logs page and says nothing a counter does not say better. Levels 3 and
4 print the premaster and master secrets and the key block, so they never go on
a page any signed-in user can read. The reason a handshake fails is in
`dtls.last_error`; the reason a datagram does not leave or arrive is in
`udp.send.last_error` and `udp.receive.last_error`. Reading a session's secrets
stays a job for the test keys and a capture (`docs/verification/`).
