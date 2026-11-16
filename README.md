# MiniReactor
基于Linux epoll的单线程Reactor TCP网络库

## Features
- 非阻塞TCP通信
- Echo Server
- 定时器
- 输入输出缓冲区

## 核心架构
*EventLoop*: 事件循环，驱动Poller和Timerqueue
*Poller* / *EpollPoller*: epoll封装，fd -> Channel映射
*Channel*: fd + 事件 + 回调绑定，事件分发
*Socket*: RAII管理fd, 封装bind/listen/accept
*InetAddress*: *sockaddrin*值对象，IP/端口协议
*Buffer*: 应用层缓冲区，非阻塞读写缓冲
*Acceptor*: 监听fd，接受新连接
*TcpConnection*: 连接对象，管理connfd的读写与生命周期
*TcpServer*: 管理Acceptor和所有连接
*TimerQueue*: 定时器，基于timerfd + std::set

## 测试
```bash
cd build
ctest --output-on-failure
```

ASan/UBSan 构建:

```bash
cmake -S . -B build-asan-ubsan -DCMAKE_BUILD_TYPE=Debug \
      -DENABLE_SANITIZERS=ON
cmake --build build-asan -j
cd build-asan && ctest --output-on-failure
```

## 当前限制
- 尚未实现多线程Reactor
- 完整背压机制
- 跨线程安全任务调度
- ...
