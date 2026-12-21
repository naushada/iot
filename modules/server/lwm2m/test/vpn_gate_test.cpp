// The per-device VPN switch: parsing, switching, and the tenant-scoped view.
#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "vpn_gate.hpp"

namespace {

namespace gate = server::lwm2m::vpn_gate;

TEST(VpnGate, EverythingIsOffByDefault) {
    EXPECT_FALSE(gate::enabled("[]", "A1"));
    EXPECT_FALSE(gate::enabled("", "A1"));
}

TEST(VpnGate, ListedDevicesAreOn) {
    EXPECT_TRUE(gate::enabled(R"(["A1","B2"])", "B2"));
    EXPECT_FALSE(gate::enabled(R"(["A1","B2"])", "C3"));
}

TEST(VpnGate, ADamagedValueTurnsEveryDeviceOff) {
    for (const char* bad : {"garbage", "{}", "null", R"("A1")", "[1,2]"}) {
        EXPECT_FALSE(gate::enabled(bad, "A1")) << bad;
    }
    // Non-string entries are ignored, the strings around them still count.
    EXPECT_TRUE(gate::enabled(R"([1,"A1",null])", "A1"));
}

TEST(VpnGate, SwitchingOnAndOffKeepsTheListSortedAndUnique) {
    std::string list = "[]";
    list = gate::with(list, "B2", true);
    list = gate::with(list, "A1", true);
    list = gate::with(list, "A1", true);
    EXPECT_EQ(list, R"(["A1","B2"])");
    list = gate::with(list, "A1", false);
    EXPECT_EQ(list, R"(["B2"])");
    list = gate::with(list, "Z9", false);  // Not listed: no change.
    EXPECT_EQ(list, R"(["B2"])");
}

TEST(VpnGate, SwitchingRepairsADamagedValue) {
    EXPECT_EQ(gate::with("garbage", "A1", true), R"(["A1"])");
}

TEST(VpnGate, OnlyListedEndpointRowsAreVisible) {
    const std::string rows =
        R"([{"endpoint":"A1","tenant":"acme"},{"endpoint":"B2"}])";
    EXPECT_TRUE(gate::visible(rows, "A1"));
    EXPECT_TRUE(gate::visible(rows, "B2"));
    EXPECT_FALSE(gate::visible(rows, "C3"));
    EXPECT_FALSE(gate::visible("[]", "A1"));
    EXPECT_FALSE(gate::visible("garbage", "A1"));
}

TEST(VpnGate, TheViewShowsOnlyTheCallersRowsAndNoOtherSerials) {
    // The caller's endpoints, already scoped. "OTHER" is another tenant's
    // device that is on in the shared list.
    const std::string mine =
        R"([{"endpoint":"A1","tenant":"acme"},{"endpoint":"B2"}])";
    const std::string shared = R"(["A1","OTHER"])";
    const auto view = nlohmann::json::parse(gate::view(mine, shared));
    ASSERT_EQ(view.size(), 2U);
    EXPECT_EQ(view[0]["endpoint"], "A1");
    EXPECT_EQ(view[0]["tenant"], "acme");
    EXPECT_TRUE(view[0]["enabled"].get<bool>());
    EXPECT_EQ(view[1]["endpoint"], "B2");
    EXPECT_EQ(view[1]["tenant"], "default");
    EXPECT_FALSE(view[1]["enabled"].get<bool>());
    EXPECT_EQ(gate::view(mine, shared).find("OTHER"), std::string::npos);
}

TEST(VpnGate, TheViewToleratesBadInput) {
    EXPECT_EQ(gate::view("garbage", "[]"), "[]");
    EXPECT_EQ(gate::view(R"([1,{"x":1},{"endpoint":""}])", "[]"), "[]");
}

}  // namespace
