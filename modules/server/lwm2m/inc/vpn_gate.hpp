/// Per-device VPN switch (esp32/docs/08-cloud-vpn-feature.md).
///
/// cloud.vpn.enabled.endpoints is a JSON array of device serials. A device is
/// OFF unless listed, so the DM server pushes no certificates or VPN endpoint
/// to it. Header-only and pure so the DM server, iot-httpd and the tests share
/// one definition.
#pragma once

#include <algorithm>
#include <set>
#include <string>

#include <nlohmann/json.hpp>

namespace server::lwm2m::vpn_gate {

/// The data-store key holding the serials that have VPN switched on.
inline constexpr const char* kKey = "cloud.vpn.enabled.endpoints";

/// Parses the key's value into a set. Anything that is not an array of strings
/// is treated as empty: a damaged value turns the VPN off, never on.
inline std::set<std::string> parse(const std::string& list_json) {
    std::set<std::string> out;
    const auto arr = nlohmann::json::parse(list_json, nullptr, false);
    if (!arr.is_array()) return out;
    for (const auto& item : arr) {
        if (item.is_string()) out.insert(item.get<std::string>());
    }
    return out;
}

/// True when the device has VPN switched on.
inline bool enabled(const std::string& list_json, const std::string& serial) {
    return parse(list_json).count(serial) != 0;
}

/// Returns the list with `serial` switched on or off. Sorted, no duplicates.
inline std::string with(const std::string& list_json, const std::string& serial,
                        bool on) {
    auto set = parse(list_json);
    if (on) {
        set.insert(serial);
    } else {
        set.erase(serial);
    }
    nlohmann::json arr = nlohmann::json::array();
    for (const auto& s : set) arr.push_back(s);
    return arr.dump();
}

/// True when `serial` is a row of an endpoint array ({"endpoint":..} rows, as
/// in cloud.endpoints). Pass the array already scoped to the caller's tenant,
/// so a tenant operator can only switch their own devices.
inline bool visible(const std::string& endpoints_json,
                    const std::string& serial) {
    const auto arr = nlohmann::json::parse(endpoints_json, nullptr, false);
    if (!arr.is_array()) return false;
    return std::any_of(arr.begin(), arr.end(), [&](const nlohmann::json& row) {
        return row.is_object() && row.value("endpoint", std::string()) == serial;
    });
}

/// Builds the Features-tab view: one row per visible endpoint with its switch.
/// Only the caller's own devices appear, and other tenants' serials in the
/// shared list never leave the server.
inline std::string view(const std::string& endpoints_json,
                        const std::string& list_json) {
    const auto on = parse(list_json);
    nlohmann::json out = nlohmann::json::array();
    const auto arr = nlohmann::json::parse(endpoints_json, nullptr, false);
    if (arr.is_array()) {
        for (const auto& row : arr) {
            if (!row.is_object()) continue;
            const std::string ep = row.value("endpoint", std::string());
            if (ep.empty()) continue;
            std::string tenant = row.value("tenant", std::string());
            if (tenant.empty()) tenant = "default";
            out.push_back({{"endpoint", ep},
                           {"tenant", tenant},
                           {"enabled", on.count(ep) != 0}});
        }
    }
    return out.dump();
}

}  // namespace server::lwm2m::vpn_gate
