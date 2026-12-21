-- Keys of the ESP32 device (docs/03-config.md). Names follow modules/*/schemas.
-- "access" is the lowest role that may change a key.
return {
  version = 1,

  config = {
    ["iot.serial"] = { access = "engineer", type = "string", default = "" },
    ["iot.dev.mode"] = { access = "engineer", type = "boolean", default = true },
    ["iot.bs.uri"] = { access = "engineer", type = "string", default = "" },
    ["iot.bs.psk.key"] = { access = "engineer", type = "opaque", default = "", secret = true },
    ["iot.bs.psk.override"] = { access = "engineer", type = "boolean", default = false },
    ["iot.bs.psk.identity"] = { access = "engineer", type = "string", default = "" },
    ["net.custom.rules"] = { access = "engineer", type = "string", default = "[]" },
    ["auth.users.admin.password.hash"] = { access = "admin", type = "string", default = "8c6976e5b5410415bde908bd4dee15dfb167a9c873fc4bb8a81f6f2ab448a918", secret = true },
    ["auth.users.accounts"] = { access = "admin", type = "string", default = "[]", secret = true },
  },

  state = {
    -- mirrors of config
    ["iot.serial"] = { type = "string" },
    ["iot.dev.mode"] = { type = "boolean" },
    ["iot.bs.uri"] = { type = "string" },
    ["iot.bs.psk.key"] = { type = "opaque", secret = true },
    ["iot.bs.psk.override"] = { type = "boolean" },
    ["iot.bs.psk.identity"] = { type = "string" },
    ["auth.users.admin.password.hash"] = { type = "string", secret = true },
    ["auth.users.accounts"] = { type = "string", secret = true },
    ["net.custom.rules"] = { type = "string" },
    -- readings only
    ["iot.version"]         = { type = "string" },
    ["iot.conn.state"]      = { type = "string" },
    ["iot.dm.uri"]          = { type = "string" },
    ["net.iface.active.ip"] = { type = "string" },
    ["iot.heap.free"]       = { type = "integer", volatile = true },
    ["iot.heap.min"]        = { type = "integer", volatile = true },
    ["wifi.scan.results"]   = { type = "string", volatile = true },
    ["net.state"]                  = { type = "string" },
    ["net.rules.applied.count"]    = { type = "integer" },
    ["net.last.apply.unix"]        = { type = "integer" },
  },
}
