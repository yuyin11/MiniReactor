
#include <catch2/catch_test_macros.hpp>
#include <string>
#include <unistd.h>

#include "reactor/net/buffer.h"

using namespace reactor::net;

TEST_CASE("Buffer initial state", "[buffer][initial]") {
  Buffer buf;
  REQUIRE(buf.readableBytes() == 0);
  REQUIRE(buf.prependableBytes() == Buffer::kCheapPrepend);
  REQUIRE(buf.writableBytes() == Buffer::kInitialSize - Buffer::kCheapPrepend);
}

TEST_CASE("Buffer append and retrieve", "[buffer]") {
  Buffer buf;
  std::string msg = "hello, buffer";
  buf.append(msg);
  REQUIRE(buf.readableBytes() == msg.size());
  REQUIRE(std::string(buf.peek(), buf.readableBytes()) == msg);

  SECTION("retrieve part") {
    buf.retrieve(5);
    REQUIRE(buf.readableBytes() == msg.size() - 5);
    REQUIRE(std::string(buf.peek(), buf.readableBytes()) == ", buffer");
  }

  SECTION("retrieve all") {
    std::string got = buf.retrieveAllAsString();
    REQUIRE(got == msg);
    REQUIRE(buf.readableBytes() == 0);
  }

  SECTION("retrieveAsString") {
    std::string got = buf.retrieveAsString(5);
    REQUIRE(got == "hello");
    REQUIRE(buf.readableBytes() == msg.size() - 5);
  }
}

TEST_CASE("Buffer move and expansion", "[buffer]") {
  Buffer buf(16);
  std::string msg = "ABCDEF";
  buf.append(msg);
  buf.retrieve(2);
  REQUIRE(buf.prependableBytes() == 10);

  SECTION("move") {
    buf.append("GHIJ");
    REQUIRE(buf.prependableBytes() + buf.readableBytes() +
                buf.writableBytes() ==
            16);
    REQUIRE(buf.prependableBytes() == 8);
    REQUIRE(std::string(buf.peek(), buf.readableBytes()) == "CDEFGHIJ");
  }

  SECTION("kuorong") {
    buf.append("GHIJK");
    REQUIRE(buf.prependableBytes() == 10);
    REQUIRE(buf.prependableBytes() + buf.readableBytes() +
                buf.writableBytes() ==
            19);
    REQUIRE(std::string(buf.peek(), buf.readableBytes()) == "CDEFGHIJK");
  }
}

TEST_CASE("Buffer preserves data after consuming and appending",
          "[buffer][integrity]") {
  Buffer buf(16);
  std::string msg("ABCDEFGHIJ");
  buf.append(msg);
  REQUIRE(buf.readableBytes() == 10);
  buf.retrieve(4);
  REQUIRE(buf.readableBytes() == 6);
  buf.append("KLMNOP");
  REQUIRE(buf.readableBytes() == 12);

  REQUIRE(buf.retrieveAllAsString() == "EFGHIJKLMNOP");
}
