# 16. HTTPS for the device UI

| Hardware | Web UI |
|---|---|
| ESP32-S3 | HTTP, or HTTPS when `http.secure` is `true` |
| ESP32 (DevKit) | HTTP only; `http.secure` is refused |
| Linux emulation | as the ESP32-S3, for testing |

The DevKit firmware does not include the TLS server.

## Settings

All need the admin role. They are read at start: **reboot after a change.**

| Key | Default | Meaning |
|---|---|---|
| `http.secure` | `false` | `true`: serve HTTPS; `http.port` only redirects |
| `http.port` | `80` | plain HTTP |
| `https.port` | `443` | HTTPS |

With `http.secure` on, the plain port answers a page request with a 307 to
HTTPS and refuses API calls and anything but GET with a 403, as such a request
has already crossed the network. With it off, nothing listens on `https.port`.
`http.access` (03) applies to both ports. The session cookie gets `Secure`.

The screens have no control for these keys yet; set them through the API:

```
curl -c jar -d '{"id":"admin","password":"..."}' http://10.20.0.1/api/v1/auth/login
curl -b jar -d '{"pairs":[{"key":"http.secure","value":true}]}' \
    http://10.20.0.1/api/v1/db/set
```

## Certificate

The device makes its own ECDSA P-256 key and self-signed certificate at the
first start with HTTPS on, and keeps them in the `config` partition. Browsers
warn about it; the owner accepts it once.

| Field | Value |
|---|---|
| Common name | `iot-<serial>`; with no serial, `iot-<last 3 MAC bytes>` |
| Alternative names | `iot-<serial>`, `iot-<serial>.local`, and `<iot.hostname>.local` if set |

A new `iot.hostname` gives a new certificate at the next start, with the same
key. An IP address is not among the names, so a browser also reports a name
mismatch there. The certificate is self-signed: the names identify the device
but prove nothing until its key is pinned or a trusted authority signs it.

- Valid from 2026-01-01 to 9999-12-31, so it needs no clock and no renewal.
  Apple devices will not *trust* a server certificate valid for over 825 days
  if it is installed as trusted; clicking through the warning is unaffected.
- A factory reset removes it, and a new one is made.
- One made before the fix for #611 has an empty extensions field, which Chrome
  refuses with no way past. The device replaces it at the next start; the
  browser then warns once more.
- The key is stored unencrypted: whoever reads the flash has it.

## If HTTPS cannot start

The device serves no UI rather than falling back to HTTP. Recover over USB by
clearing the settings (13), which also clears networks and users.

## How the server behaves

- TLS 1.2 only. At most 8 HTTPS connections; more wait in the listen queue.
- The server closes after each response. Session tickets let a browser resume,
  which skips most of the handshake.
- The server has one thread: a full handshake holds up other requests while it
  computes.

## Memory

### Measured on the DevKit, 2026-12-23

A throwaway TLS server, with router mode on, the LwM2M client retrying its
bootstrap server, no phone traffic and no cloud session.

| Measure | Result |
|---|---|
| Image size | +11.7 KB (77 KB of the 1.5 MB app partition left) |
| Heap per open session | about 25 KB |
| Free heap with 0, 1, 2 sessions | about 69, 44, 19 KB |
| Lowest free heap seen | 12.6 KB, with 2 sessions |
| Third session | handshake failed (`-0x7f00`, no memory) |
| Full, resumed handshake | 0.6 s, 30 to 45 ms |
| Key and certificate | 0.4 s |
| 424 KB download | 1.1 s |

Two sessions are too few: a browser opens several connections, and every open
UI tab holds one with its long-poll. mbedTLS's dynamic buffers, which would
shrink a session, cannot be built together with DTLS, which the cloud
connection needs. Hence no HTTPS on the DevKit.

### Image size as built

| Firmware | `iot_esp32.bin` | Free in the 1.5 MB app partition |
|---|---|---|
| ESP32 (no TLS server) | 1,488,944 bytes | 83,920 bytes |
| ESP32-S3 (with HTTPS) | 1,507,088 bytes | 65,776 bytes |

The S3 has little room left until the 16 MB layout arrives.

The whole path was run in the Linux emulation: the UI over HTTPS, the redirect,
the refused plain login, the `Secure` cookie and 20 parallel requests.

### ESP32-S3: measured 2026-12-29

The firmware enables PSRAM and lets mbedTLS allocate from it
(`sdkconfig.defaults.esp32s3`). The setting is for **octal** PSRAM, as on the
ESP32-S3-WROOM-1-N16R8; a quad (R2) module needs `CONFIG_SPIRAM_MODE_QUAD`. A
board whose PSRAM does not start still boots, with far less room for sessions.

On an N16R8 board PSRAM starts, and each open session takes about 24 KB of a
heap of over 8 MB; all 8 sessions fit. The figures, and what was not measured,
are in [18](18-s3-bringup.md).

The hardware for a prototype needs PSRAM. External flash does not help here:
the shortage is RAM.
