
#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <sys/epoll.h>
#include <vector>

namespace reactor::net {
class Channel;
class Poller;
class TimerQueue;

class EventLoop {
public:
  using ChannelList = std::vector<Channel *>;
  using TimerId = uint64_t;
  using TimerCallback = std::function<void()>;

  EventLoop();
  ~EventLoop();

  EventLoop(EventLoop const &) = delete;
  EventLoop operator=(EventLoop const &) = delete;

  void loop();
  void quit() { quit_ = true; }

  void updateChannel(Channel *);
  void removeChannel(Channel *);

  TimerId runAfter(int64_t delayMs, TimerCallback cb);
  TimerId runEvery(int64_t intervalMs, TimerCallback cb);
  void cancelTimer(TimerId id);

private:
  std::unique_ptr<Poller> poller_;
  std::unique_ptr<TimerQueue> timerQueue_;
  ChannelList activeChannels_;
  bool quit_{false};
};

} // namespace reactor::net
