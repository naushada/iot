/// PSK provisioning (tasks E/K/G) — pure policy tests.

#include <gtest/gtest.h>

#include "provisioning_policy.hpp"
#include "psk_gen.hpp"
#include "tenant_policy.hpp"

using iot::resolve_endpoint;

TEST(EndpointResolution, CliOverrideWins) {
    auto r = resolve_endpoint("urn:dev:cli", std::string("SER123"),
                              /*is_rpi*/true, "DETECT");
    EXPECT_TRUE(r.ready);
    EXPECT_EQ("urn:dev:cli", r.endpoint);
    EXPECT_EQ("", r.serial_to_write);   // never auto-writes on override
}

TEST(EndpointResolution, DataStoreSerialUsedWhenNoCli) {
    auto r = resolve_endpoint("", std::string("SER123"), true, "DETECT");
    EXPECT_TRUE(r.ready);
    EXPECT_EQ("SER123", r.endpoint);
    EXPECT_EQ("", r.serial_to_write);   // already persisted
}

TEST(EndpointResolution, RpiAutoFillWhenSerialEmpty) {
    auto r = resolve_endpoint("", std::nullopt, /*is_rpi*/true, "100000abcd");
    EXPECT_TRUE(r.ready);
    EXPECT_EQ("100000abcd", r.endpoint);
    EXPECT_EQ("100000abcd", r.serial_to_write);  // signal caller to persist
}

TEST(EndpointResolution, RpiAutoFillWhenSerialBlank) {
    // ds_serial present but empty string behaves like "not set".
    auto r = resolve_endpoint("", std::string(""), true, "100000abcd");
    EXPECT_TRUE(r.ready);
    EXPECT_EQ("100000abcd", r.serial_to_write);
}

TEST(EndpointResolution, NonRpiNoSerialDefers) {
    auto r = resolve_endpoint("", std::nullopt, /*is_rpi*/false, "");
    EXPECT_FALSE(r.ready);
    EXPECT_EQ("", r.endpoint);
    EXPECT_EQ("", r.serial_to_write);
}

TEST(EndpointResolution, NonRpiInstallerSerialUsed) {
    auto r = resolve_endpoint("", std::string("INSTALLER-SN"), false, "");
    EXPECT_TRUE(r.ready);
    EXPECT_EQ("INSTALLER-SN", r.endpoint);
}

TEST(RestartOnPskChange, NoRestartBeforeInit) {
    EXPECT_FALSE(iot::should_restart_on_psk_change(
        /*initialized*/false, "old", "new"));
}

TEST(RestartOnPskChange, NoRestartOnSelfWrite) {
    // loaded == observed → the value we just wrote; no restart.
    EXPECT_FALSE(iot::should_restart_on_psk_change(true, "abcd", "abcd"));
}

TEST(RestartOnPskChange, RestartOnGenuineChange) {
    EXPECT_TRUE(iot::should_restart_on_psk_change(true, "abcd", "ef01"));
}

TEST(CoapClientError, ClassifiesByUpperBits) {
    EXPECT_TRUE(iot::is_coap_client_error(0x83));   // 4.03 Forbidden
    EXPECT_TRUE(iot::is_coap_client_error(0x80));   // 4.00 Bad Request
    EXPECT_FALSE(iot::is_coap_client_error(0x41));  // 2.01 Created
    EXPECT_FALSE(iot::is_coap_client_error(0xA0));  // 5.00 Server Error
}

TEST(Rebootstrap, TriggersOnDtlsFailure) {
    EXPECT_TRUE(iot::should_rebootstrap(/*dtls*/true, /*reg*/false));
}

TEST(Rebootstrap, TriggersOnRegistrationReject) {
    EXPECT_TRUE(iot::should_rebootstrap(false, true));
}

TEST(Rebootstrap, NoTriggerWhenHealthy) {
    EXPECT_FALSE(iot::should_rebootstrap(false, false));
}

// ── Zero-touch BS PSK resolver — tdd-bs-hkdf-zerotouch.md ─────────────────────

namespace {
// Shared with apps/test/psk_gen_test.cpp / test_gen_bs_psk.py.
const char* kMaster = "000102030405060708090a0b0c0d0e0f"
                      "101112131415161718191a1b1c1d1e1f";
const char* kSerial = "100000003d1f9c2e";
const char* kDerivedPsk = "223a82da7acb983c1372ec5e72c77d00"
                          "8fc40281e737bb4aea689f53600d4fe5";
// sha256("100000003d1f9c2e")[:32] — the commissioned-tier wire identity.
const char* kSha256Id = "c5dd8a100c796a384fdaec5334b0da71";
} // namespace

TEST(ResolveBsPsk, CommissionedRowWinsOverDerivation) {
    // A row keyed by sha256(serial)[:32] returns its stored key even when a
    // master is set — the device-ui-provisioned tier is unchanged.
    const std::string creds =
        R"([{"serial":"100000003d1f9c2e","bs.psk.key":"feedface"}])";
    EXPECT_EQ("feedface", iot::resolve_bs_psk(creds, kSha256Id, kMaster));
}

TEST(ResolveBsPsk, FallsBackToFormattedIdentity) {
    // A device with iot.bs.psk.override=true presents its DM-style identity at
    // the BS handshake. With no sha256 match, fall back to the formatted
    // identity / dm.psk.id and return the same bs.psk.key. No master needed.
    const std::string creds =
        R"([{"serial":"100000003d1f9c2e",)"
        R"("identity":"rpi100000003d1f9c2e@cloud.local",)"
        R"("dm.psk.id":"rpi100000003d1f9c2e@cloud.local",)"
        R"("bs.psk.key":"feedface"}])";
    EXPECT_EQ("feedface",
              iot::resolve_bs_psk(creds, "rpi100000003d1f9c2e@cloud.local", ""));
    // The canonical sha256 path still resolves the same row.
    EXPECT_EQ("feedface", iot::resolve_bs_psk(creds, kSha256Id, ""));
}

TEST(ResolveBsPsk, FormattedIdentityNoMatchYieldsEmpty) {
    // A formatted identity for an unprovisioned serial, no master → no key.
    const std::string creds =
        R"([{"serial":"100000003d1f9c2e",)"
        R"("identity":"rpi100000003d1f9c2e@cloud.local",)"
        R"("bs.psk.key":"feedface"}])";
    EXPECT_EQ("", iot::resolve_bs_psk(creds, "rpiDEADBEEF@cloud.local", ""));
}

TEST(ResolveBsPsk, DerivesFromRawSerialWhenNoRow) {
    // Zero-touch: no row, master set, peer presented its raw serial verbatim.
    EXPECT_EQ(kDerivedPsk, iot::resolve_bs_psk("[]", kSerial, kMaster));
}

TEST(ResolveBsPsk, NoMasterAndNoRowYieldsEmpty) {
    EXPECT_EQ("", iot::resolve_bs_psk("[]", kSerial, ""));
}

TEST(ResolveBsPsk, EmptyPresentedYieldsEmpty) {
    EXPECT_EQ("", iot::resolve_bs_psk("[]", "", kMaster));
}

TEST(ResolveBsPsk, MalformedCredentialsFallsThroughToDerive) {
    // Garbage credentials must not crash; with a master we still derive.
    EXPECT_EQ(kDerivedPsk, iot::resolve_bs_psk("not json", kSerial, kMaster));
    EXPECT_EQ("", iot::resolve_bs_psk("not json", kSerial, ""));
}

TEST(ShouldMintDm, MintsWhenNoRow) {
    EXPECT_TRUE(iot::should_mint_dm("[]", kSerial));
    EXPECT_TRUE(iot::should_mint_dm(
        R"([{"serial":"other"}])", kSerial));
}

TEST(ShouldMintDm, ReusesWhenRowExists) {
    EXPECT_FALSE(iot::should_mint_dm(
        R"([{"serial":"100000003d1f9c2e","dm.psk.key":"x"}])", kSerial));
}

TEST(ShouldMintDm, EmptySerialOrBadJsonNeverMints) {
    EXPECT_FALSE(iot::should_mint_dm("[]", ""));
    EXPECT_TRUE(iot::should_mint_dm("not json", kSerial));  // no row → mint
}

// ── DM identity + zero-touch DM resolver ─────────────────────────────────────

namespace {
// derive_dm_psk_hex(kMaster, kSerial), computed independently.
const char* kDerivedDm = "f9123ef9d4cc65bca1586fe27faff3e7"
                         "0adde77d266b30fc3645f49466f5113a";
} // namespace

TEST(DmIdentity, FormatAndParseRoundTrip) {
    EXPECT_EQ("rpi100000003d1f9c2e@cloud.local",
              iot::format_dm_identity(kSerial));
    EXPECT_EQ(kSerial,
              iot::serial_from_dm_identity(iot::format_dm_identity(kSerial)));
}

TEST(DmIdentity, ParseRejectsNonMatching) {
    EXPECT_EQ("", iot::serial_from_dm_identity("rpi@cloud.local"));     // no serial
    EXPECT_EQ("", iot::serial_from_dm_identity("100000003d1f9c2e"));    // raw serial
    EXPECT_EQ("", iot::serial_from_dm_identity("rpiX@example.com"));    // wrong suffix
    EXPECT_EQ("", iot::serial_from_dm_identity(""));
}

TEST(DeriveDmPsk, DiffersFromBsAndIsDeterministic) {
    EXPECT_EQ(kDerivedDm, iot::derive_dm_psk_hex(kMaster, kSerial));
    EXPECT_NE(iot::derive_bs_psk_hex(kMaster, kSerial),
              iot::derive_dm_psk_hex(kMaster, kSerial));   // domain-separated
    EXPECT_EQ("", iot::derive_dm_psk_hex("", kSerial));    // no master
}

TEST(ResolveDmPsk, CommissionedRowWinsOverDerivation) {
    const std::string creds =
        R"([{"dm.psk.id":"rpi100000003d1f9c2e@cloud.local","dm.psk.key":"cafe"}])";
    EXPECT_EQ("cafe", iot::resolve_dm_psk(
        creds, "rpi100000003d1f9c2e@cloud.local", kMaster));
}

TEST(ResolveDmPsk, DerivesWhenNoRow) {
    EXPECT_EQ(kDerivedDm, iot::resolve_dm_psk(
        "[]", iot::format_dm_identity(kSerial), kMaster));
}

TEST(ResolveDmPsk, NoMasterOrUnparseableYieldsEmpty) {
    EXPECT_EQ("", iot::resolve_dm_psk("[]", iot::format_dm_identity(kSerial), ""));
    EXPECT_EQ("", iot::resolve_dm_psk("[]", "not-a-dm-id", kMaster));
    EXPECT_EQ("", iot::resolve_dm_psk("[]", "", kMaster));
}

// ── Multi-tenant resolution — Option B: device-agnostic (tdd §3) ─────────────
// The device presents its BARE serial regardless of tenant; the tenant lives
// only in the matched cred row's "tenant" tag (serials are globally unique).

TEST(ResolveBsPskTenant, BareIdentityMatchesRegardlessOfTag) {
    // Untagged AND tenant-tagged rows both resolve under the device's bare
    // sha256(serial)[:32] — the device never sends its tenant.
    const std::string def =
        R"([{"serial":"100000003d1f9c2e","bs.psk.key":"feedface"}])";
    EXPECT_EQ("feedface", iot::resolve_bs_psk(def, kSha256Id, kMaster));

    const std::string acme =
        R"([{"serial":"100000003d1f9c2e","tenant":"acme","bs.psk.key":"acmekey"}])";
    EXPECT_EQ("acmekey", iot::resolve_bs_psk(acme, kSha256Id, ""));
}

// ── plan_bs_account (Option B) ──────────────────────────────────────────────

TEST(PlanBsAccount, DefaultCommissionedIsBareLegacy) {
    const std::string creds =
        R"([{"serial":"100000003d1f9c2e","bs.psk.key":"bs","dm.psk.id":)"
        R"("rpi100000003d1f9c2e@cloud.local","dm.psk.key":"dm"}])";
    auto p = iot::plan_bs_account(/*ep*/kSerial, creds, /*tenants*/"[]",
                                  "coaps://h:5683", /*master*/"");
    EXPECT_TRUE(p.ok);
    EXPECT_EQ(p.tenant, "default");
    EXPECT_EQ(p.serial, kSerial);
    EXPECT_EQ(p.bs_identity, std::string(kSha256Id));
    EXPECT_EQ(p.dm_identity, "rpi100000003d1f9c2e@cloud.local");
    EXPECT_EQ(p.dm_uri, "coaps://h:5683");
}

TEST(PlanBsAccount, TenantFromRowBareIdentitiesPerTenantUri) {
    // The device still sends the BARE serial; the tenant is the row's tag, and
    // identities stay bare. The tenant only selects the per-tenant dm.uri.
    const std::string tenants =
        R"([{"id":"acme","dm.uri":"coaps://acme.example:5683","status":"active"}])";
    const std::string creds =
        R"([{"serial":"100000003d1f9c2e","tenant":"acme","bs.psk.key":"abs",)"
        R"("dm.psk.id":"rpi100000003d1f9c2e@cloud.local","dm.psk.key":"adm"}])";
    auto p = iot::plan_bs_account(/*ep=bare serial*/kSerial, creds, tenants,
                                  "coaps://global:5683", "");
    EXPECT_TRUE(p.ok);
    EXPECT_EQ(p.tenant, "acme");                       // from the row's tag
    EXPECT_EQ(p.bs_identity, std::string(kSha256Id));  // bare, not tenant-qualified
    EXPECT_EQ(p.dm_identity, "rpi100000003d1f9c2e@cloud.local");  // bare
    EXPECT_EQ(p.dm_key, "adm");
    EXPECT_EQ(p.dm_uri, "coaps://acme.example:5683");  // per-tenant override
}

TEST(PlanBsAccount, RejectsUnknownOrSuspendedTenantOnRow) {
    const std::string creds =
        R"([{"serial":"100000003d1f9c2e","tenant":"acme","bs.psk.key":"abs",)"
        R"("dm.psk.id":"rpi100000003d1f9c2e@cloud.local","dm.psk.key":"adm"}])";
    EXPECT_FALSE(iot::plan_bs_account(kSerial, creds, "[]",
                                      "coaps://h:5683", "").ok);       // unknown
    EXPECT_FALSE(iot::plan_bs_account(kSerial, creds,
                 R"([{"id":"acme","status":"suspended"}])",
                 "coaps://h:5683", "").ok);                            // suspended
}

TEST(PlanBsAccount, DefaultZeroTouchAndRejects) {
    auto z = iot::plan_bs_account(kSerial, "[]", "[]", "coaps://h:5683", kMaster);
    EXPECT_TRUE(z.ok);
    EXPECT_TRUE(z.zero_touch);
    EXPECT_EQ(z.bs_identity, std::string(kSerial));   // raw serial (override path)
    EXPECT_EQ(z.dm_identity, "rpi100000003d1f9c2e@cloud.local");
    EXPECT_EQ(z.dm_key, kDerivedDm);

    EXPECT_FALSE(iot::plan_bs_account(kSerial, "[]", "[]", "coaps://h:5683", "").ok);
    EXPECT_FALSE(iot::plan_bs_account(kSerial, "[]", "[]", /*no dm.uri*/"", kMaster).ok);
}

// ── identity_owns_endpoint: ep= must be the device that holds the key ────

namespace {

// Two commissioned boards, shaped like the cloud's rows.
const char* kTwoBoards =
    R"([{"serial":"100000003d1f9c2e","bs.psk.key":"aa","dm.psk.key":"bb",)"
    R"("identity":"rpi100000003d1f9c2e@cloud.local",)"
    R"("dm.psk.id":"rpi100000003d1f9c2e@cloud.local"},)"
    R"({"serial":"0123456789ab","bs.psk.key":"cc","dm.psk.key":"dd",)"
    R"("identity":"rpi0123456789ab@cloud.local",)"
    R"("dm.psk.id":"rpi0123456789ab@cloud.local"}])";
const char* kOtherSerial = "0123456789ab";
const char* kOwnDm = "rpi100000003d1f9c2e@cloud.local";

}  // namespace

TEST(IdentityOwnsEndpoint, ABoardMayNameItself) {
    // What a board really sends: sha256(serial) to BS, the DM identity to DM.
    EXPECT_TRUE(iot::identity_owns_endpoint(kTwoBoards, kSha256Id, kSerial, true));
    EXPECT_TRUE(iot::identity_owns_endpoint(kTwoBoards, kOwnDm, kSerial, false));
    // iot.bs.psk.override: the DM-style identity at the BS handshake.
    EXPECT_TRUE(iot::identity_owns_endpoint(kTwoBoards, kOwnDm, kSerial, true));
}

TEST(IdentityOwnsEndpoint, AndNoOther) {
    EXPECT_FALSE(iot::identity_owns_endpoint(kTwoBoards, kSha256Id, kOtherSerial, true));
    EXPECT_FALSE(iot::identity_owns_endpoint(kTwoBoards, kOwnDm, kOtherSerial, true));
    EXPECT_FALSE(iot::identity_owns_endpoint(kTwoBoards, kOwnDm, kOtherSerial, false));
    EXPECT_FALSE(iot::identity_owns_endpoint(kTwoBoards, kOwnDm, "unknown", false));
}

TEST(IdentityOwnsEndpoint, NothingIsRefused) {
    EXPECT_FALSE(iot::identity_owns_endpoint(kTwoBoards, "", kSerial, true));
    EXPECT_FALSE(iot::identity_owns_endpoint(kTwoBoards, kSha256Id, "", true));
    EXPECT_FALSE(iot::identity_owns_endpoint("[]", "", "", false));
}

TEST(IdentityOwnsEndpoint, ZeroTouchNamesTheSerialTheKeyCameFrom) {
    EXPECT_TRUE(iot::identity_owns_endpoint("[]", kSerial, kSerial, true));
    EXPECT_TRUE(iot::identity_owns_endpoint("[]", kOwnDm, kSerial, false));
    EXPECT_TRUE(iot::identity_owns_endpoint(
        "[]", "rpi100000003d1f9c2e@acme.cloud.local", kSerial, false));
    EXPECT_FALSE(iot::identity_owns_endpoint("[]", kSerial, kOtherSerial, true));
    EXPECT_FALSE(iot::identity_owns_endpoint("[]", kOwnDm, kOtherSerial, false));
    EXPECT_FALSE(iot::identity_owns_endpoint("damaged", "junk", kSerial, false));
}

TEST(IdentityOwnsEndpoint, ARowNamingAnotherBoardCannotBeUsedToReachIt) {
    // An earlier row already answers for the name a later row claims.
    const std::string rows =
        R"([{"serial":"victim","bs.psk.key":"aa"},)"
        R"({"serial":"mine","identity":"victim","bs.psk.key":"bb",)"
        R"("dm.psk.id":"rpimine@cloud.local","dm.psk.key":"cc"}])";
    EXPECT_FALSE(iot::identity_owns_endpoint(rows, "rpimine@cloud.local",
                                             "victim", true));
    EXPECT_TRUE(iot::identity_owns_endpoint(rows, "rpimine@cloud.local",
                                            "mine", true));
}
