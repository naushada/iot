/// @file
/// @brief HttpSession tests over real loopback sockets and the ACE reactor:
/// a receiver that does not read must not hold up other requests.

#include <ace/INET_Addr.h>
#include <ace/Reactor.h>
#include <ace/SOCK_Acceptor.h>
#include <ace/SOCK_Connector.h>
#include <ace/Thread.h>
#include <gtest/gtest.h>

#include <atomic>
#include <chrono>
#include <cstddef>
#include <string>
#include <thread>

#include "router.hpp"
#include "session.hpp"
#include "worker.hpp"

namespace {

using http_server::HttpParser;
using http_server::HttpResponse;

// Far more than the socket buffers hold, so the send has to wait.
constexpr std::size_t kBigBody = 32 * 1024 * 1024;

class SessionTest : public ::testing::Test {
 protected:
  void SetUp() override {
    router_.add("GET", "/big", [](const HttpParser::Request&) {
      HttpResponse r;
      r.body.assign(kBigBody, 'x');
      return r;
    });
    router_.add("GET", "/small", [](const HttpParser::Request&) {
      HttpResponse r;
      r.body = "small-reply";
      return r;
    });
    pool_.start();
    ASSERT_EQ(acceptor_.open(ACE_INET_Addr(u_short(0), "127.0.0.1")), 0);
    ASSERT_EQ(acceptor_.get_local_addr(addr_), 0);
  }

  void TearDown() override {
    big_.close();  // ends the send that is still waiting
    small_.close();
    pool_.stop();
    stop_ = true;
    if (loop_.joinable()) loop_.join();
    ACE_Reactor::instance()->close();
    ACE_Reactor::close_singleton();
    acceptor_.close();
  }

  // Connects `client`, and registers the accepted end as a session.
  void Connect(ACE_SOCK_Stream& client) {
    ACE_SOCK_Connector connector;
    ASSERT_EQ(connector.connect(client, addr_), 0);
    ACE_SOCK_Stream server;
    ASSERT_EQ(acceptor_.accept(server), 0);
    auto* session = new http_server::HttpSession(router_, nullptr, &pool_);
    session->set_handle(server.get_handle());
    server.set_handle(ACE_INVALID_HANDLE);
    ASSERT_EQ(ACE_Reactor::instance()->register_handler(
                  session, ACE_Event_Handler::READ_MASK),
              0);
  }

  void RunReactor() {
    loop_ = std::thread([this] {
      ACE_Reactor::instance()->owner(ACE_Thread::self());
      while (!stop_) {
        ACE_Time_Value tick(0, 10 * 1000);
        ACE_Reactor::instance()->handle_events(tick);
        pool_.drain_reactor();
      }
    });
  }

  static void Send(ACE_SOCK_Stream& client, const std::string& path) {
    const std::string req =
        "GET " + path + " HTTP/1.1\r\nConnection: keep-alive\r\n\r\n";
    ASSERT_EQ(client.send_n(req.data(), req.size()),
              static_cast<ssize_t>(req.size()));
  }

  // Reads until `done(data)` holds or nothing arrives for two seconds.
  template <typename Done>
  static std::string Read(ACE_SOCK_Stream& client, Done done) {
    std::string data;
    char buf[65536];
    while (!done(data)) {
      ACE_Time_Value wait(std::chrono::seconds(2).count());
      const ssize_t n = client.recv(buf, sizeof(buf), &wait);
      if (n <= 0) break;
      data.append(buf, static_cast<std::size_t>(n));
    }
    return data;
  }

  static bool HasSmallReply(const std::string& d) {
    return d.find("small-reply") != std::string::npos;
  }

  http_server::Router router_;
  http_server::WorkerPool pool_{2};
  ACE_SOCK_Acceptor acceptor_;
  ACE_INET_Addr addr_;
  ACE_SOCK_Stream big_;
  ACE_SOCK_Stream small_;
  std::atomic<bool> stop_{false};
  std::thread loop_;
};

TEST_F(SessionTest, AReceiverThatDoesNotReadHoldsUpNobodyElse) {
  Connect(big_);
  Connect(small_);
  RunReactor();

  Send(big_, "/big");  // and never read
  std::this_thread::sleep_for(std::chrono::milliseconds(300));
  Send(small_, "/small");

  EXPECT_TRUE(HasSmallReply(Read(small_, HasSmallReply)));
}

TEST_F(SessionTest, ALargeResponseArrivesWholeAndTheConnectionIsReused) {
  Connect(big_);
  RunReactor();

  Send(big_, "/big");
  const std::string got = Read(big_, [](const std::string& d) {
    const auto head = d.find("\r\n\r\n");
    return head != std::string::npos && d.size() >= head + 4 + kBigBody;
  });
  const auto head = got.find("\r\n\r\n");
  ASSERT_NE(head, std::string::npos);
  EXPECT_EQ(got.size() - head - 4, kBigBody);

  Send(big_, "/small");
  EXPECT_TRUE(HasSmallReply(Read(big_, HasSmallReply)));
}

}  // namespace
