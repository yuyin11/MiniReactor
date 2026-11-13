
#include "reactor/net/timerqueue.h"
#include "reactor/net/channel.h"

#include <cassert>
#include <cstdint>
#include <cstring>
#include <ctime>
#include <memory>
#include <sys/time.h>
#include <sys/timerfd.h>
#include <unistd.h>
#include <utility>
#include <vector>

namespace reactor::net {
namespace {
int64_t nowMs() {
  timespec ts;
  ::clock_gettime(CLOCK_MONOTONIC, &ts);
  return static_cast<int64_t>(ts.tv_sec) * 1000 + ts.tv_nsec / 1000000;
}
} // namespace

bool TimerQueue::TimerComp::operator()(Timer const *a, Timer const *b) const {
  if (a->whenMs != b->whenMs)
    return a->whenMs < b->whenMs;
  return a->id < b->id;
}

TimerQueue::TimerQueue(EventLoop *loop)
    : loop_(loop),
      timerfd_(timerfd_create(CLOCK_MONOTONIC, TFD_NONBLOCK | TFD_CLOEXEC)),
      timerChannel_(std::make_unique<Channel>(loop, timerfd_)) {
  assert(timerfd_ > 0);
  timerChannel_->setReadCallback([this] { handleRead(); });
  timerChannel_->enableReading();
}

TimerQueue::~TimerQueue() {
  timerChannel_->disableAll();
  timerChannel_->remove();
  ::close(timerfd_);
}

TimerQueue::TimerId TimerQueue::runAfter(int64_t delayMs, TimerCallback cb) {
  return addTimer(nowMs() + delayMs, 0, std::move(cb));
}

TimerQueue::TimerId TimerQueue::runEvery(int64_t intervalMs, TimerCallback cb) {
  return addTimer(nowMs() + intervalMs, intervalMs, std::move(cb));
}

TimerQueue::TimerId TimerQueue::addTimer(int64_t whenMs, int64_t intervalMs,
                                         TimerCallback cb) {
  TimerId id = nextId_++;

  auto timer = std::make_unique<Timer>();
  timer->id = id;
  timer->whenMs = whenMs;
  timer->intervalMs = intervalMs;
  timer->callback = std::move(cb);

  Timer *raw = timer.get();
  timers_[id] = std::move(timer);

  bool earliestChanged =
      ordered_.empty() || raw->whenMs < (*ordered_.begin())->whenMs;
  ordered_.insert(raw);

  if (earliestChanged) {
    resetTimerfd();
  }
  return id;
}

void TimerQueue::cancel(TimerId id) {
  auto it = timers_.find(id);
  if (it == timers_.end())
    return;

  Timer *t = it->second.get();
  bool wasEarliest = !ordered_.empty() && *ordered_.begin() == t;

  ordered_.erase(t);
  timers_.erase(it);

  if (wasEarliest) {
    resetTimerfd();
  }
}

void TimerQueue::handleRead() {
  uint64_t expirations = 0;
  ssize_t n = ::read(timerfd_, &expirations, sizeof(expirations));
  (void)n;

  int64_t now = nowMs();

  // get expired
  std::vector<Timer *> expired;
  while (!ordered_.empty() && (*ordered_.begin())->whenMs <= now) {
    Timer *t = *ordered_.begin();
    ordered_.erase(ordered_.begin());
    expired.push_back(t);
  }

  // run
  for (Timer *t : expired) {
    TimerId id = t->id;
    TimerCallback cb = t->callback;
    bool isRepeat = (t->intervalMs > 0);

    cb();

    if (isRepeat) {
      auto it = timers_.find(id);
      if (it != timers_.end()) {
        Timer *timer = it->second.get();
        timer->whenMs = nowMs() + timer->intervalMs;
        ordered_.insert(timer);
      }
    } else {
      timers_.erase(id);
    }
  }

  // reset
  resetTimerfd();
}

void TimerQueue::resetTimerfd() {
  itimerspec its;
  std::memset(&its, 0, sizeof(its));

  if (!ordered_.empty()) {
    int64_t whenMs = (*ordered_.begin())->whenMs;
    int64_t delayMs = whenMs - nowMs();
    if (delayMs <= 0)
      delayMs = 1;
    its.it_value.tv_sec = delayMs / 1000;
    its.it_value.tv_nsec = (delayMs % 1000) * 1000000;
  }
  ::timerfd_settime(timerfd_, 0, &its, nullptr);
}

} // namespace reactor::net
