# 08. Cloud: enable or disable VPN

Status: **built** (M2b), on the assumption of Q2 (a switch per device).

## UI

A new sidebar tab, **Features**, in the cloud UI. It lists devices in a
`clr-datagrid` with a VPN switch per device. New devices start **disabled**.

## Data

One new key, `cloud.vpn.enabled.endpoints`: a JSON array of serials. Empty by
default.

## Behaviour

| Device VPN | DM server | Cloud UI |
|---|---|---|
| disabled | sends no certificates or VPN endpoint | "Launch UI" is greyed out |
| enabled | as today | as today |

The cloud still creates certificates at provisioning, so enabling needs no
re-provisioning.

Disabling stops further pushes. It does not remove certificates from a device
that has them, or cut a tunnel that is up. Cutting a device off stays with
deprovisioning.

## Upgrade effect

Existing Raspberry Pi devices also start disabled. Tunnels already set up keep
working, because the certificates are on the device. A newly added or reflashed
Pi gets no VPN until it is switched on.

## Changes made

- Cloud UI: the **Features** tab (a `clr-datagrid`, one switch per device,
  Admin access to change). The Endpoints page greys out "Launch UI" for a device
  whose VPN is off.
- DM server (`apps/src/main.cpp`): reads the list every tick and skips the
  certificate push for a device not on it. A list it cannot read counts as empty,
  so it fails to off, never to on.
- Schema (`cloud.lua`): `cloud.vpn.enabled.endpoints`.
- `iot-httpd`: the list is one shared array, so a tenant operator may not write
  or read it through `db/set` or `db/get` (403, and `[]`). They use
  `GET` / `POST /api/v1/cloud/vpn`, which show and change only devices of their
  own tenant; another tenant's device answers "not found".
- Shared logic is `modules/server/lwm2m/inc/vpn_gate.hpp` (header only, with unit
  tests), so the DM server and `iot-httpd` agree on one definition.

Not done: an audit-log entry for each switch (the audit list watches `db/set`
keys; this goes through its own route).

## Alternative

One fleet-wide switch is simpler, but turning it on for the Pi devices would
restart certificate pushes to every ESP32 device (Q2).
