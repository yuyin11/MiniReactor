
#pragma once

#include <sys/epoll.h>

#include <cstdint>
#include <functional>
#include <memory>
#include <vector>

namespace reactor::net {
class Channel;
class Poller;
class TimerQueue;

class EventLoop {
public:
  using ChannelList = std::vector<Channel*>;
  using TimerId = uint64_t;
  using TimerCallback = std::function<void()>;

  EventLoop();
  ~EventLoop();

  EventLoop(EventLoop const&) = delete;
  EventLoop operator=(EventLoop const&) = delete;

  // 事件循环
  void loop();
  void quit() { quit_ = true; }

  void updateChannel(Channel*);
  void removeChannel(Channel*);

  TimerId runAfter(int64_t delayMs, TimerCallback cb);
  TimerId runEvery(int64_t intervalMs, TimerCallback cb);
  void cancelTimer(TimerId id);

private:
  std::unique_ptr<Poller> poller_;
  std::unique_ptr<TimerQueue> timerQueue_;
  ChannelList activeChannels_;  // 获取就绪事件，并进行分发
  bool quit_{false};
};

}  // namespace reactor::net
