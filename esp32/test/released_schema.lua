-- The keys of the last release, v1.7.0: a copy of its config/schema.lua.
-- Replace it after each release (docs/19-release.md).
-- Keys of the ESP32 device (docs/03-config.md). Names follow modules/*/schemas.
-- "access" is the lowest role that may change a key.
return {
  version = 1,

  config = {
    ["iot.serial"] = { access = "engineer", type = "string", default = "" },
    -- the mDNS name, <name>.local; empty = iot-<serial>
    ["iot.hostname"] = { access = "engineer", type = "string", default = "" },
    ["iot.dev.mode"] = { access = "engineer", type = "boolean", default = true },
    -- let the cloud open the UI over a connection the board makes (docs/21);
    -- never while the admin password is the built-in one
    ["iot.relay.enable"] = { access = "admin", type = "boolean", default = true },
    -- seconds the relay connection may take nothing before the board drops it,
    -- 5 to 3600: a weak Wi-Fi link stalls for tens of seconds
    ["iot.relay.stall.sec"] = { access = "engineer", type = "integer", default = 120 },
    ["iot.bs.uri"] = { access = "engineer", type = "string", default = "" },
    -- seconds between the pings that hold the NAT mapping open, 0 to 3600;
    -- 0 = none, then only registration updates (lifetime - 30 s) hold it: set
    -- 20 behind a NAT that drops idle UDP sooner than that
    ["iot.nat.keepalive"] = { access = "engineer", type = "integer", default = 0 },
    ["iot.bs.psk.key"] = { access = "engineer", type = "opaque", default = "", secret = true },
    ["iot.bs.psk.override"] = { access = "engineer", type = "boolean", default = false },
    ["iot.bs.psk.identity"] = { access = "engineer", type = "string", default = "" },
    ["net.custom.rules"] = { access = "engineer", type = "string", default = "[]" },
    -- "lan": with router mode on, the UI answers its access point only; "all": every side
    ["http.access"] = { access = "admin", type = "string", default = "lan" },
    -- read at start: reboot after a change. secure = HTTPS (ESP32-S3 only), http.port then redirects
    ["http.secure"] = { access = "admin", type = "boolean", default = false },
    ["http.port"] = { access = "admin", type = "integer", default = 80 },
    ["https.port"] = { access = "admin", type = "integer", default = 443 },
    ["services.net.router.enable"] = { access = "admin", type = "boolean", default = false },
    -- the router's own access point; empty name/key = "iot-<mac>" and the key made on first boot
    -- the uplinks to join: JSON [{"ssid","psk","priority","key_mgmt"}], highest priority first
    ["wifi.networks"] = { access = "admin", type = "string", default = "[]" },
    ["wifi.ap.ip"] = { access = "admin", type = "string", default = "10.20.0.1" },
    -- the driver's country code; "01" = world safe mode. Limits channels and power.
    ["wifi.country"] = { access = "admin", type = "string", default = "01" },
    -- one radio: the power covers the station and the access point, in dBm (2 to 20)
    ["wifi.tx.power"] = { access = "admin", type = "integer", default = 20 },
    -- 0 = automatic; a joined station's channel takes precedence
    ["wifi.ap.channel"] = { access = "admin", type = "integer", default = 0 },
    ["wifi.ap.ssid"] = { access = "admin", type = "string", default = "" },
    ["wifi.ap.psk"] = { access = "admin", type = "opaque", default = "", secret = true },
    ["auth.users.admin.password.hash"] = { access = "admin", type = "string", default = "8c6976e5b5410415bde908bd4dee15dfb167a9c873fc4bb8a81f6f2ab448a918", secret = true },
    ["auth.users.accounts"] = { access = "admin", type = "string", default = "[]", secret = true },
    -- the version a cloud update installed, to report after the restart
    ["update.cloud.version"] = { access = "admin", type = "string", default = "" },
    -- when the last update was installed, in seconds since 1970; 0 = not known
    ["update.last.time"] = { access = "admin", type = "integer", default = 0 },
  },

  state = {
    -- mirrors of config
    ["iot.serial"] = { type = "string" },
    ["iot.hostname"] = { type = "string" },
    ["iot.dev.mode"] = { type = "boolean" },
    ["iot.relay.enable"] = { type = "boolean" },
    ["iot.relay.stall.sec"] = { type = "integer" },
    ["iot.bs.uri"] = { type = "string" },
    ["iot.nat.keepalive"] = { type = "integer" },
    ["iot.bs.psk.key"] = { type = "opaque", secret = true },
    ["iot.bs.psk.override"] = { type = "boolean" },
    ["iot.bs.psk.identity"] = { type = "string" },
    ["auth.users.admin.password.hash"] = { type = "string", secret = true },
    ["auth.users.accounts"] = { type = "string", secret = true },
    ["update.cloud.version"] = { type = "string" },
    ["update.last.time"] = { type = "integer" },
    ["net.custom.rules"] = { type = "string" },
    ["http.access"] = { type = "string" },
    ["http.secure"] = { type = "boolean" },
    ["http.port"] = { type = "integer" },
    ["https.port"] = { type = "integer" },
    ["services.net.router.enable"] = { type = "boolean" },
    ["wifi.networks"] = { type = "string" },
    ["wifi.ap.ip"] = { type = "string" },
    ["wifi.country"] = { type = "string" },
    ["wifi.tx.power"] = { type = "integer" },
    ["wifi.ap.channel"] = { type = "integer" },
    ["wifi.ap.ssid"] = { type = "string" },
    ["wifi.ap.psk"] = { type = "opaque", secret = true },
    -- readings only
    ["iot.version"]         = { type = "string" },
    ["iot.conn.state"]      = { type = "string" },
    ["iot.dm.uri"]          = { type = "string" },
    ["net.iface.active.ip"] = { type = "string" },
    ["iot.heap.free"]       = { type = "integer", volatile = true },
    ["iot.heap.min"]        = { type = "integer", volatile = true },
    ["wifi.scan.results"]   = { type = "string", volatile = true },
    ["net.nat.flows"]       = { type = "string", volatile = true },
    ["wifi.ap.clients"]     = { type = "string", volatile = true },
    ["net.routes"]          = { type = "string", volatile = true },
    ["net.ifaces"]          = { type = "string", volatile = true },
    ["net.dns"]             = { type = "string", volatile = true },
    ["iot.stats"]           = { type = "string", volatile = true },
    ["net.iface.active"]    = { type = "string" },
    ["services.ds.state"]             = { type = "string" },
    ["services.httpd.state"]          = { type = "string" },
    ["services.net.router.state"]     = { type = "string" },
    ["services.wifi.client.state"]    = { type = "string" },
    ["services.lwm2m.client.state"]   = { type = "string" },
    ["wifi.assoc.state"]    = { type = "string" },
    ["wifi.assoc.ssid"]     = { type = "string" },
    ["wifi.signal.rssi"]    = { type = "integer", volatile = true },
    ["wifi.dhcp.state"]     = { type = "string" },
    ["wifi.dhcp.ip"]        = { type = "string" },
    ["wifi.dhcp.mask"]      = { type = "string" },
    ["wifi.dhcp.gateway"]   = { type = "string" },
    ["wifi.dhcp.dns"]       = { type = "string" },
    ["net.state"]                  = { type = "string" },
    ["net.rules.applied.count"]    = { type = "integer" },
    ["net.last.apply.unix"]        = { type = "integer" },
  },
}
