
#pragma once

#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <set>

namespace reactor::net {
class EventLoop;
class Channel;

class TimerQueue {
public:
  using TimerId = uint64_t;
  using TimerCallback = std::function<void()>;

  explicit TimerQueue(EventLoop *loop);
  ~TimerQueue();

  TimerQueue(TimerQueue const &) = delete;
  TimerQueue operator=(TimerQueue const &) = delete;

  // disposable
  TimerId runAfter(int64_t delayMs, TimerCallback cb);

  // repeat
  TimerId runEvery(int64_t intervalMs, TimerCallback cb);

  void cancel(TimerId id);

private:
  struct Timer {
    TimerId id;
    int64_t whenMs;     // absolute expiration time
    int64_t intervalMs; // 0 = disposable, >0 = repeat interval
    TimerCallback callback;
  };

  struct TimerComp {
    bool operator()(Timer const *a, Timer const *b) const;
  };

  TimerId addTimer(int64_t whenMs, int64_t intervalMs, TimerCallback cb);
  void handleRead();
  void resetTimerfd();

  EventLoop *loop_;
  int timerfd_;
  std::unique_ptr<Channel> timerChannel_;

  std::map<TimerId, std::unique_ptr<Timer>> timers_;
  std::set<Timer *, TimerComp> ordered_;
  TimerId nextId_{1};
};

} // namespace reactor::net
