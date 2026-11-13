
#include "reactor/net/eventloop.h"
#include "reactor/net/inetaddress.h"
#include "reactor/net/tcpconnection.h"
#include "reactor/net/tcpserver.h"

#include <csignal>
#include <cstdio>
#include <string>
#include <unistd.h>

using namespace reactor::net;

int main() {
  ::signal(SIGPIPE, SIG_IGN);

  EventLoop loop;
  TcpServer server(&loop, InetAddress(8888));

  server.setMessageCallback(
      [](TcpConnection::TcpConnectionPtr const &conn, Buffer *buf) {
        std::string msg = buf->retrieveAllAsString();
        fprintf(stderr, "[echo] fd=%d recv %zu bytes: %s\n", conn->fd(),
                msg.size(), msg.c_str());
        conn->send(msg);
      });

  server.start();
  loop.loop();
}
