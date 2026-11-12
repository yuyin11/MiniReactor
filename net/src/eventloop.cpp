
#include "reactor/net/eventloop.h"
#include "reactor/net/channel.h"
#include "reactor/net/epollpoller.h"
#include "reactor/net/poller.h"
#include "reactor/net/timerqueue.h"

#include <memory>
#include <sys/epoll.h>
#include <unistd.h>

namespace reactor::net {
EventLoop::EventLoop()
    : poller_(std::make_unique<EpollPoller>(this)),
      timerQueue_(std::make_unique<TimerQueue>(this)) {}

EventLoop::~EventLoop() = default;

void EventLoop::loop() {
  while (!quit_) {
    activeChannels_.clear();
    poller_->poll(10000, &activeChannels_);

    for (Channel *ch : activeChannels_) {
      ch->handleEvent();
    }
  }
}

void EventLoop::updateChannel(Channel *channel) {
  poller_->updateChannel(channel);
}

void EventLoop::removeChannel(Channel *channel) {
  poller_->removeChannel(channel);
}

EventLoop::TimerId EventLoop::runAfter(int64_t delayMs, TimerCallback cb) {
  return timerQueue_->runAfter(delayMs, std::move(cb));
}

EventLoop::TimerId EventLoop::runEvery(int64_t intervalMs, TimerCallback cb) {
  return timerQueue_->runEvery(intervalMs, std::move(cb));
}

void EventLoop::cancelTimer(TimerId id) { timerQueue_->cancel(id); }

} // namespace reactor::net
