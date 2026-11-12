
#include "reactor/net/eventloop.h"
#include "reactor/net/timerqueue.h"

#include <cstdio>

using namespace reactor::net;

int main() {
  EventLoop loop;
  loop.runAfter(1000, [] { printf("[1000ms] after\n"); });
  loop.runAfter(2000, [] { printf("[2000ms] after\n"); });

  auto id = loop.runEvery(500, [] { printf("[500ms] every\n"); });

  loop.runAfter(3000, [&loop, id] {
    printf("[3000ms] cancel every timer\n");
    loop.cancelTimer(id);
  });

  loop.runAfter(4000, [&loop] {
    printf("[4000ms] quit\n");
    loop.quit();
  });

  loop.loop();
  return 0;
}
