
#pragma once

#include <map>

#include "reactor/net/poller.h"

namespace reactor::net {

class EpollPoller : public Poller {
public:
  explicit EpollPoller(EventLoop* loop);
  ~EpollPoller() override;

  void poll(int timeoutMs, ChannelList* activeChannels) override;
  // 封装系统调用，管理fd的事件注册和监听
  void updateChannel(Channel* channel) override;
  void removeChannel(Channel* channel) override;

private:
  static int const kInitEventListSize = 16;

  void update(int operation, Channel* channel);                               // updateChannel, removeChannel
  void fillActiveChannels(int numEvents, ChannelList* activeChannels) const;  // poll

  int epollfd_;
  std::vector<epoll_event> readyEvents_;
  std::map<int, Channel*> channels_;
};
}  // namespace reactor::net
