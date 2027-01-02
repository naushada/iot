# 03. Configuration (Lua)

Two containers. `config` is what was asked for. `state` mirrors every config key
with what is in effect, and adds readings such as modem and vehicle data.

```lua
return {
  version = 1,

  config = {
    ["cell.apn"]       = { access = "engineer", type = "string", default = "" },
    ["iot.bs.psk.key"] = { access = "engineer", type = "opaque", secret = true },
  },

  state = {
    -- mirrors of config
    ["cell.apn"]       = { type = "string" },
    ["iot.bs.psk.key"] = { type = "opaque", secret = true },
    -- readings only
    ["cell.signal.dbm"] = { type = "string", volatile = true },
    ["vehicle.speed"]   = { type = "string", volatile = true, notify = "every" },
  },
}
```

## Access control

Every key has an `access` label: the lowest role that may change or delete it.
`admin` ranks above `engineer`, which ranks above `viewer`.

| Role | `access = "engineer"` keys | `access = "admin"` keys | Actions |
|---|---|---|---|
| admin | read, write, delete | read, write, delete | all, including factory reset and users |
| engineer | read, write, delete | read | reboot, Wi-Fi scan |
| viewer | read | read | none |

- A key with no label is `admin`.
- Delete means back to the default.
- `secret = true` keys can be written by a permitted role but read by nobody.
- `state` cannot be written by any role.
- Proposed labels: user accounts are `admin`; other config, including the PSK
  keys, is `engineer`.
- Roles apply to people using the device UI. LwM2M writes from the cloud and
  modules inside the firmware are not subject to them.

## Rules

- Only `config` can be written from outside (web UI, or LwM2M writes).
- Only the module that owns a key writes its `state`.
- `notify` is `"change"` (default) or `"every"` (see 01, data store).
- Every `config` key has a `state` mirror. A build-time test enforces it.
- When config and state differ, the change is not yet in effect.
- A state entry may carry `error` (text): the change could not be applied, or a
  reading failed or is older than 3 poll intervals.
- A secret is never copied into `state`; the mirror only says `{"set":true}`.

A state entry as read: `{"value": "...", "error": "...", "updated": <unix time>}`.

## Cloud

The containers live on the device. The cloud reads the same LwM2M objects as
today (04), which are filled from `state`.

## Storage

- Schema and defaults are built into the firmware.
- Changed `config` values are stored in `/data/config.lua`, on the `config`
  partition. Secrets are not encrypted.
- `state` is kept in RAM and rebuilt at boot.
- NVS holds the generated access point password (and the radio's calibration).
- Factory reset erases all of it (below).

## Updates and rollbacks

Both firmware slots share `/data/config.lua`, so each release must be able to
read what another one saved.

- A saved entry the firmware does not know, or does not accept, is not used but
  is written back unchanged. Resetting the key or a factory reset removes it.
- **A key never changes its type or meaning.** Add a new key instead.
- **To rename a key**, give the new one `was = "old.key"`. It takes the old
  value when it has none of its own, and the old entry stays for a rollback.
  The type stays the same.
- `test/config_test.cc` compares the schema with the last release's,
  `test/released_schema.lua`, and fails if a key is gone or changed type. A key
  dropped on purpose is listed in that test.

This protects rollbacks to firmware that has it; older firmware still drops
what it does not know.

## Factory reset

Started by an admin on the Advanced page (`POST /v1/actions/factory-reset`).
There is no marker file and one restart:

1. The core task empties the saved config, so every key is its `schema.lua`
   default.
2. It formats the `config` partition (settings, users, certificate) and erases
   NVS (the generated access point password).
3. It restarts.
4. The device starts as new: default login, no saved networks, a new access
   point password on the USB console and, on the ESP32-S3, a new certificate.

What each partition holds, and what a reset does to it (ESP32-S3 names; the
DevKit has one `factory` and one `www` partition, and no `otadata`):

| Partition | Holds | Factory reset |
|---|---|---|
| `config` | changed settings (`config.lua`, with secrets and saved Wi-Fi networks), user accounts, the web UI's certificate and key | **erased** |
| `nvs` | generated access point password, Wi-Fi and system data | **erased** |
| `www_0`, `www_1` | web UI and `schema.lua`, which has the **defaults** | kept |
| `ota_0`, `ota_1` | firmware, the running one and the previous one | kept |
| `otadata` | which firmware slot boots | kept |
| `phy_init` | radio calibration defaults | kept |

The running settings are not stored: they are built in RAM at each start from
the running slot's `schema.lua` with `config.lua` on top. So after a reset the
device has the defaults of the firmware it is running, and does not go back to
an older firmware.

The firmware and the web UI are not touched, so a Wi-Fi network built into the
firmware is still there. If power is lost during step 2, the settings are
already empty, but the old access point password may survive; run the reset
again.

The Linux device differs: the UI creates `/run/iot/factory-reset.request`, a
systemd path unit sees it at once, and `iot-factory-reset` wipes the state and
reboots (also one restart).

## Keys

Reused from `modules/*/schemas`: `iot.*`, `wifi.*`, `cell.*`, `gps.*`,
`vehicle.*`, `net.iface.active.ip`, `log.level`. Pin numbers and the modem
profile are build settings.

`http.access` (admin) says who reaches the web UI. It applies to new connections,
without a restart.

| Value | Router mode on | Router mode off |
|---|---|---|
| `lan` (default) | the access point's clients only | every address |
| `wan` | every address but the access point's clients; everyone while there is no uplink | every address |
| `all` | every address | every address |

With `lan`, join the access point and open `http://10.20.0.1/` (`wifi.ap.ip`).
The client's address is checked, not the address it connected to. The Linux
emulation has no access point and ignores the key.

`http.secure`, `http.port` and `https.port` set how the web server listens
([16](16-https.md)). They are read at start.

`iot.hostname` (engineer) is the device's name on the local network
([17](17-mdns.md)).
