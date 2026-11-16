
#include <catch2/catch_test_macros.hpp>

#include "reactor/net/eventloop.h"
#include "reactor/net/inetaddress.h"
#include "reactor/net/tcpconnection.h"
#include "reactor/net/tcpserver.h"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

#include <atomic>
#include <cerrno>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

using namespace reactor::net;

namespace {

class SocketFd {
public:
  explicit SocketFd(int fd = -1) : fd_(fd) {}
  ~SocketFd() {
    if (fd_ >= 0)
      ::close(fd_);
  }
  SocketFd(const SocketFd &) = delete;
  SocketFd &operator=(const SocketFd &) = delete;
  int get() const { return fd_; }
  int release() {
    const int raw = fd_;
    fd_ = -1;
    return raw;
  }

private:
  int fd_;
};

// Pick a free port without hard-coding 8888. There is a small race between
// closing the probe socket and TcpServer binding the same port.
uint16_t findAvailablePort() {
  SocketFd probe(::socket(AF_INET, SOCK_STREAM, 0));
  if (probe.get() < 0)
    throw std::runtime_error("socket() failed");

  sockaddr_in addr{};
  addr.sin_family = AF_INET;
  addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  addr.sin_port = htons(0);
  if (::bind(probe.get(), reinterpret_cast<sockaddr *>(&addr), sizeof(addr)) <
      0)
    throw std::runtime_error("bind(port 0) failed");

  socklen_t len = sizeof(addr);
  if (::getsockname(probe.get(), reinterpret_cast<sockaddr *>(&addr), &len) < 0)
    throw std::runtime_error("getsockname() failed");
  return ntohs(addr.sin_port);
}

SocketFd connectClient(uint16_t port) {
  int raw = ::socket(AF_INET, SOCK_STREAM, 0);
  if (raw < 0)
    throw std::runtime_error("client socket() failed");
  SocketFd sock(raw);

  timeval timeout{};
  timeout.tv_sec = 2;
  if (::setsockopt(sock.get(), SOL_SOCKET, SO_RCVTIMEO, &timeout,
                   sizeof(timeout)) < 0 ||
      ::setsockopt(sock.get(), SOL_SOCKET, SO_SNDTIMEO, &timeout,
                   sizeof(timeout)) < 0)
    throw std::runtime_error("setsockopt(timeout) failed");

  sockaddr_in addr{};
  addr.sin_family = AF_INET;
  addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  addr.sin_port = htons(port);
  if (::connect(sock.get(), reinterpret_cast<sockaddr *>(&addr), sizeof(addr)) <
      0)
    throw std::runtime_error("connect() failed");

  return SocketFd(sock.release());
}

void sendAll(int fd, std::string_view data) {
  size_t offset = 0;
  while (offset < data.size()) {
    const ssize_t n =
        ::send(fd, data.data() + offset, data.size() - offset, MSG_NOSIGNAL);
    if (n > 0) {
      offset += static_cast<size_t>(n);
    } else if (n < 0 && errno == EINTR) {
      continue;
    } else {
      throw std::runtime_error("send() failed or timed out");
    }
  }
}

std::string recvExact(int fd, size_t byteCount) {
  std::string result(byteCount, '\0');
  size_t offset = 0;
  while (offset < byteCount) {
    const ssize_t n = ::recv(fd, result.data() + offset, byteCount - offset, 0);
    if (n > 0) {
      offset += static_cast<size_t>(n);
    } else if (n < 0 && errno == EINTR) {
      continue;
    } else {
      throw std::runtime_error("recv() failed, timed out, or reached EOF");
    }
  }
  return result;
}

// Each client opens a connection, exchanges one payload, then disconnects.
// The EventLoop runs on the Catch2 test thread, avoiding cross-thread quit().
void runEchoScenario(const std::vector<std::string> &payloads) {
  REQUIRE_FALSE(payloads.empty());

  const uint16_t port = findAvailablePort();
  EventLoop loop;
  TcpServer server(&loop, InetAddress(port));
  server.setMessageCallback(
      [](const TcpConnection::TcpConnectionPtr &connection, Buffer *buffer) {
        connection->send(buffer->retrieveAllAsString());
      });
  server.start();

  std::vector<std::string> errors(payloads.size());
  std::atomic<size_t> finished{0};
  std::vector<std::thread> clients;
  clients.reserve(payloads.size());

  for (size_t i = 0; i < payloads.size(); ++i) {
    clients.emplace_back([&, i]() {
      try {
        auto client = connectClient(port);
        sendAll(client.get(), payloads[i]);
        if (recvExact(client.get(), payloads[i].size()) != payloads[i])
          throw std::runtime_error("echo content mismatch");
      } catch (const std::exception &e) {
        errors[i] = e.what();
      }
      finished.fetch_add(1, std::memory_order_release);
    });
  }

  bool allConnectionsClosed = false;
  bool timedOut = false;

  loop.runEvery(20, [&]() {
    if (finished.load(std::memory_order_acquire) == payloads.size() &&
        server.connectionSize() == 0) {
      allConnectionsClosed = true;
      loop.quit();
    }
  });
  loop.runAfter(3000, [&]() {
    timedOut = true;
    loop.quit();
  });

  loop.loop();
  for (auto &client : clients)
    client.join();

  for (size_t i = 0; i < errors.size(); ++i) {
    INFO("Client " << i << ": " << errors[i]);
    REQUIRE(errors[i].empty());
  }
  REQUIRE_FALSE(timedOut);
  REQUIRE(allConnectionsClosed);
}

} // namespace

TEST_CASE("TcpServer echoes one client's data", "[tcpserver][integration]") {
  runEchoScenario({"Hello MiniReactor"});
}

TEST_CASE("TcpServer handles simultaneous client connections",
          "[tcpserver][integration]") {
  runEchoScenario({"AAAA", "BBBB", "CCCC"});
}

TEST_CASE("TcpServer preserves binary data", "[tcpserver][integration]") {
  runEchoScenario({std::string("ABC\0DEF\0GHI", 11)});
}
