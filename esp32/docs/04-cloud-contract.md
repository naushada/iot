# 04. Cloud contract

An ESP32 device must look like any other device to the unchanged cloud.

## 1. Identity and PSK

| Item | Value |
|---|---|
| serial (= endpoint) | factory base MAC, 12 lowercase hex characters |
| BS identity | `sha256(serial)`, first 32 hex characters |
| BS PSK | 16 bytes (32 hex), generated in the device UI, pasted into cloud Endpoints |
| DM identity | `rpi<serial>@cloud.local` (27 characters; the limit is 32). The `rpi` prefix is what the cloud creates |
| DM PSK | delivered at bootstrap |
| cipher | TLS_PSK_WITH_AES_128_CCM_8, DTLS 1.2 |

The device uses mbedTLS from ESP-IDF; the cloud keeps tinydtls. PSK key
exchange and the CCM cipher must be enabled in the build settings. The Linux
emulation uses mbedTLS too, so M1 tests this pairing early.

Custom-identity override and HKDF zero-touch are not in version 1.

## 2. Bootstrap

`POST /bs?ep=<serial>`; accept TLV writes of `/0/0`, `/0/1`, `/1/101`, then
`POST /bs` (finish). Commit all together. Store the DM URI, identity and key.

## 3. Registration

- `POST /rd?ep=&lt=&lwm2m=1.1&b=U` with the object list.
- Update at `lifetime - 30 s`. The default lifetime 90 keeps NAT mappings open.
- A failed DM handshake or a 4.xx reply leads back to bootstrap.

## 4. Resources the server reads

| Path | Content | Key |
|---|---|---|
| `/3/0/3` | firmware version | `iot.version` |
| `/4/0/4` | LAN IP | `net.iface.active.ip` |
| `/6/0/0`, `/6/0/1` | latitude, longitude | `gps.lat`, `gps.lon` |
| `/33000/0/0..7` | speed, rpm, coolant, throttle, load, fuel, iat, maf | `vehicle.*` |
| `/33000/0/8`, `/10` | DTCs, bus link | `vehicle.dtc`, `vehicle.link` |
| `/5/0/3`, `/5`, `/26` | update state, result, reason | `iot.update.*` |

The server polls about every 30 s.

## 4a. Telemetry push (LwM2M Send)

The device pushes vehicle and GPS values as soon as they are published: `POST
/dp`, SenML CBOR, confirmable, using the existing codec.

- Values published within the minimum interval go in one message. The interval is
  `iot.telemetry.sample.secs` (existing key, default 5).
- `iot.telemetry.send.enable` (existing key) turns it on; on by default for ESP32.
- While not registered, samples are dropped in version 1.

**Cloud change needed.** `lwm2m-dm` already receives and decodes a Send, but only
logs it (`onSendReport`, "persist deferred"). It must write the values into
`cloud.vehicle.telemetry`, so the existing map and history show them. No cloud UI
change is expected. To check: GPS in the same message, and whether history keeps
every update or only the latest.

## 5. Writes and executes

- `/5/0/1` package URL, then execute `/5/0/2` (see 06).

## 6. VPN placeholder

The DM server sends the VPN certificate family to Object 2048 on every poll
(about 30 s) until the device's tunnel is up. The VPN switch in 08 stops this:
with VPN disabled for a device, nothing is sent. It is disabled by default.

The device still accepts Object 2048 writes, replies 2.04 and discards them, in
case someone enables VPN for it by mistake.

With no tunnel the cloud shows no public IP for the device.
