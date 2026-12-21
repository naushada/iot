# 08. Cloud: enable or disable VPN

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

## Changes needed

- Cloud UI: the Features tab.
- DM server (`apps/src/main.cpp`): check the list before pushing.
- Schema (`cloud.lua`): the new key.
- `iot-httpd`: a tenant user may change only their own devices. The key is one
  shared array, and a plain `db/set` would let one tenant overwrite another's
  entries.

## Alternative

One fleet-wide switch is simpler, but turning it on for the Pi devices would
restart certificate pushes to every ESP32 device (Q2).
