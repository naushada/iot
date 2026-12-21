# 10. Debug access and device logs

## SSH (development firmware only)

- Included at build time in the development build. The production build does not
  contain the SSH code. It is not a runtime switch.
- It gives a console with a fixed set of commands (get and set keys, logs, free
  memory, reboot). There is no Linux shell.
- Key-based login only.
- The SSH library for ESP-IDF, and its licence, are still to be chosen.
- The USB serial console is available as well.

## Logs to the cloud

Chosen: **a log endpoint of its own**, separate from device management, feeding
Elasticsearch (or OpenSearch).

```
device ── CoAP/DTLS-PSK ──> log receivers ──> queue ──> indexer ──> Elasticsearch
          (own address)     (many, stateless)
```

- Log traffic cannot slow down registration or OTA, and scales on its own.
- Devices never talk to Elasticsearch directly: that would put database
  credentials on every device and leave nothing to absorb bursts.
- Same message format as LwM2M Send (SenML CBOR) and the same per-device PSK
  scheme. The receiver must be able to look up or derive each device's key.
- The default address is in the Lua config (`iot.log.uri`, new): a DNS name set
  for your deployment at build time. Behind that name the receivers can be moved
  or load balanced without touching devices. The cloud or device UI can override
  it.
- Having an address does not turn logging on. That is a separate setting,
  `iot.log.enable` (new), off by default.
- A second DTLS session costs RAM, so it is opened to send and closed when idle.

## Control from the cloud

Turns logging on for many devices, and overrides the built-in address if needed.

| Cloud key (new) | Meaning |
|---|---|
| `cloud.log.uri` | override address; empty keeps the built-in one |
| `cloud.log.level` | lowest level sent, default warning |
| `cloud.log.targets` | devices with logging on: `all`, a tenant, or a short list of serials; empty by default |

- Delivery: a write to a new custom object (proposed 33001: RID 0 address,
  RID 1 level, RID 2 on or off). Only devices that list this object at registration get it, so
  existing Pi devices are left alone.
- The server writes only when the device's value differs, on registration or
  update. Offline devices get it when they return.
- Writes are rate limited. At 1,000 a second, a million devices take about 17
  minutes.
- Each device waits a random time before its first connection to the receivers,
  so they are not all hit at once.
- `targets` must stay small or symbolic: a million serials in one key would repeat
  the single-list problem in the scaling design.
- Set with `ds-cli` or the existing `db/set` API, platform operator only. No cloud
  UI change.

**Cloud work:** the three keys and the push in `lwm2m-dm`.

| Rule | Value |
|---|---|
| default | off, enabled per device |
| level sent | warning and above |
| buffer | fixed size in RAM; oldest lines dropped, with a count of drops |
| batching and limit | several lines per message, with a maximum rate |
| retention | 7 days (proposed) |
| secrets | never written to the log |

Lines logged just before a crash may not be sent. Keeping a crash record in flash
is a version 2 item.

No cloud UI change: logs are searched with the Elastic tools.

### Sizing at 1,000,000 devices

Assuming every device sends one 200-byte line a minute: about 17,000 lines a
second, 1.4 billion a day, 290 GB a day before indexing and replicas. With 1% of
devices enabled it is a hundredth of that. These are assumptions, not
measurements.

The rest of the cloud is not ready for that fleet yet: see
`apps/docs/tdd-cloud-scale-1m-devices.md`.

### Not chosen

- Logs through `lwm2m-dm` to `syslog-ng`: simpler, but shares the control plane.
- Syslog from the device: unencrypted, or a certificate per device over TLS.
