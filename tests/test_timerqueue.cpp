
#include "catch2/catch_test_macros.hpp"
#include "reactor/net/eventloop.h"
#include "reactor/net/timerqueue.h"
#include <functional>
#include <vector>

using namespace reactor::net;

TEST_CASE("runAfter fires once", "[timer][runafter]") {
  EventLoop loop;
  int fired = 0;

  loop.runAfter(50, [&] { ++fired; });
  loop.runAfter(1000, [&] { loop.quit(); });
  loop.loop();
  REQUIRE(fired == 1);
}

TEST_CASE("runAfter multiple timers fire in order", "[timer][runafter]") {
  EventLoop loop;
  std::vector<int> order;

  loop.runAfter(30, [&] { order.push_back(30); });
  loop.runAfter(10, [&] { order.push_back(10); });
  loop.runAfter(20, [&] { order.push_back(20); });
  loop.runAfter(200, [&] { loop.quit(); });

  loop.loop();
  REQUIRE(order == std::vector<int>{10, 20, 30});
}

TEST_CASE("runEvery fires repeatedly", "[timer][runevery]") {
  EventLoop loop;
  int count = 0;

  loop.runEvery(20, [&] {
    ++count;
    if (count >= 3)
      loop.quit();
  });
  loop.runAfter(1000, [&] { loop.quit(); });

  loop.loop();
  REQUIRE(count >= 3);
}

TEST_CASE("cancel stops repeating timer", "[timer][cancel]") {
  EventLoop loop;
  int count = 0;
  int countAtCancel = -1;
  TimerQueue::TimerId id = 0;

  id = loop.runEvery(10, [&] { ++count; });
  loop.runAfter(55, [&] {
    loop.cancelTimer(id);
    countAtCancel = count;
  });
  loop.runAfter(1000, [&] { loop.quit(); });

  loop.loop();
  REQUIRE(countAtCancel > 0);
  REQUIRE(count == countAtCancel);
}

TEST_CASE("runAfter from inside a timer callback", "[timer][runafter]") {
  EventLoop loop;
  int count = 0;

  std::function<void()> step = [&] {
    ++count;
    if (count < 3)
      loop.runAfter(20, step);
    else
      loop.quit();
  };
  loop.runAfter(20, step);
  loop.runAfter(1000, [&] { loop.quit(); });

  loop.loop();
  REQUIRE(count == 3);
}
