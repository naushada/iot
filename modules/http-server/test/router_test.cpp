/// L18/D2 — Router unit tests.
/// Pure logic: register routes, dispatch requests, assert responses.

#include <gtest/gtest.h>

#include <fstream>

#include <string>

#include "parser.hpp"
#include "router.hpp"

using http_server::HttpParser;
using http_server::HttpResponse;
using http_server::Router;

namespace {

HttpParser::Request make_req(std::string method, std::string path,
                              std::string body = {}) {
    HttpParser::Request r;
    r.method = std::move(method);
    r.path   = std::move(path);
    r.body   = std::move(body);
    return r;
}

} // namespace

TEST(Router, Route_exact_match) {
    Router r;
    r.add("GET", "/a", [](const HttpParser::Request&) {
        HttpResponse resp;
        resp.body = "OK";
        return resp;
    });

    auto resp = r.route(make_req("GET", "/a"));
    EXPECT_EQ(200, resp.status);
    EXPECT_EQ("OK", resp.body);
}

TEST(Router, Route_method_mismatch_404) {
    Router r;
    r.add("GET", "/a", [](const HttpParser::Request&) {
        return HttpResponse{};
    });

    auto resp = r.route(make_req("POST", "/a"));
    EXPECT_EQ(405, resp.status);   // path exists but method mismatch
}

TEST(Router, Route_path_mismatch_404) {
    Router r;
    r.add("GET", "/a", [](const HttpParser::Request&) {
        return HttpResponse{};
    });

    auto resp = r.route(make_req("GET", "/b"));
    EXPECT_EQ(404, resp.status);
}

TEST(Router, Route_multiple_routes) {
    Router r;
    r.add("GET",  "/x", [](const HttpParser::Request&) {
        HttpResponse resp; resp.body = "get-x"; return resp; });
    r.add("POST", "/x", [](const HttpParser::Request&) {
        HttpResponse resp; resp.body = "post-x"; return resp; });
    r.add("GET",  "/y", [](const HttpParser::Request&) {
        HttpResponse resp; resp.body = "get-y"; return resp; });

    EXPECT_EQ("get-x",  r.route(make_req("GET",  "/x")).body);
    EXPECT_EQ("post-x", r.route(make_req("POST", "/x")).body);
    EXPECT_EQ("get-y",  r.route(make_req("GET",  "/y")).body);
}

TEST(Router, Route_handler_receives_request) {
    Router r;
    r.add("POST", "/submit", [](const HttpParser::Request& req) {
        HttpResponse resp;
        resp.body = req.body;
        return resp;
    });

    auto resp = r.route(make_req("POST", "/submit", "payload"));
    EXPECT_EQ(200, resp.status);
    EXPECT_EQ("payload", resp.body);
}

// A download that was cut off asks for the rest.
TEST(Router, Firmware_download_can_be_resumed) {
    const std::string dir = ::testing::TempDir();
    {
        std::ofstream f(dir + "/fw.tar", std::ios::binary);
        f << "0123456789";
    }
    Router r;
    r.set_firmware_dir("/firmware/", dir);
    const auto get = [&r](const std::string& range) {
        auto req = make_req("GET", "/firmware/fw.tar");
        if (!range.empty()) req.headers["range"] = range;
        return r.route(req);
    };

    auto whole = get("");
    EXPECT_EQ(200, whole.status);
    EXPECT_EQ("0123456789", whole.body);
    EXPECT_EQ("bytes", whole.headers["Accept-Ranges"]);

    auto rest = get("bytes=4-");
    EXPECT_EQ(206, rest.status);
    EXPECT_EQ("456789", rest.body);
    EXPECT_EQ("bytes 4-9/10", rest.headers["Content-Range"]);
    EXPECT_NE(std::string::npos,
              rest.to_string().find("HTTP/1.1 206 Partial Content"));

    auto middle = get("bytes=2-4");
    EXPECT_EQ("234", middle.body);
    EXPECT_EQ("bytes 2-4/10", middle.headers["Content-Range"]);
    EXPECT_EQ("789", get("bytes=7-99").body);

    auto past = get("bytes=10-");
    EXPECT_EQ(416, past.status);
    EXPECT_EQ("bytes */10", past.headers["Content-Range"]);

    // Forms that are not handled get the whole file.
    for (const char* odd : {"bytes=-3", "bytes=5-2", "bytes=0-1,4-5",
                            "items=1-", "bytes=x-"}) {
        EXPECT_EQ(200, get(odd).status) << odd;
    }
}

// A router with one console route, a device host and a console policy.
static Router isolated_router() {
    Router router;
    router.add("GET", "/api/v1/users", [](const HttpParser::Request&) {
        HttpResponse r;
        r.body = "console";
        return r;
    });
    router.set_device_hosts(
        [](const HttpParser::Request& req) {
            return req.headers.count("host") &&
                   req.headers.at("host") == "device";
        },
        [](const HttpParser::Request&) {
            HttpResponse r;
            r.body = "device";
            return r;
        });
    router.set_console_policy(
        [](const HttpParser::Request& req) {
            return req.headers.count("origin") > 0;
        },
        {{"Content-Security-Policy", "frame-ancestors 'none'"}});
    return router;
}

TEST(Router, ADeviceHostNeverReachesTheConsole) {
    HttpParser::Request req;
    req.method = "GET";
    req.path = "/api/v1/users";
    req.headers["host"] = "device";
    const auto router = isolated_router();
    EXPECT_TRUE(router.is_device_host(req));
    EXPECT_EQ(router.route(req).body, "device");
}

TEST(Router, TheConsolePolicyRefusesAndAddsHeaders) {
    HttpParser::Request req;
    req.method = "GET";
    req.path = "/api/v1/users";
    req.headers["host"] = "console";
    const auto router = isolated_router();
    const auto ok = router.route(req);
    EXPECT_EQ(ok.body, "console");
    EXPECT_EQ(ok.headers.at("Content-Security-Policy"),
              "frame-ancestors 'none'");

    req.headers["origin"] = "https://device";
    EXPECT_EQ(router.route(req).status, 403);
}

