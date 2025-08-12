#include "tcp_server.h"
#include <netdb.h>
#include <sys/socket.h>
#include <unistd.h>

namespace anyclick {

TcpServer::~TcpServer() { stop(); }

bool TcpServer::start(std::uint16_t port, ClientHandler h) {
  handler = std::move(h);
  addrinfo hints{}; hints.ai_family = AF_UNSPEC; hints.ai_socktype = SOCK_STREAM; hints.ai_flags = AI_PASSIVE;
  addrinfo* result = nullptr;
  if (getaddrinfo(nullptr, std::to_string(port).c_str(), &hints, &result) != 0) return false;
  for (addrinfo* rp = result; rp != nullptr; rp = rp->ai_next) {
    listenSock = ::socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
    if (listenSock == -1) continue;
    int yes = 1; setsockopt(listenSock, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));
    if (::bind(listenSock, rp->ai_addr, rp->ai_addrlen) == 0) break;
    ::close(listenSock); listenSock = -1;
  }
  freeaddrinfo(result);
  if (listenSock == -1) return false;
  if (::listen(listenSock, 8) != 0) { ::close(listenSock); listenSock = -1; return false; }
  running = true;
  acceptThread = std::thread([this]() {
    while (running.load()) {
      int cs = ::accept(listenSock, nullptr, nullptr);
      if (cs < 0) break;
      if (handler) std::thread(handler, cs).detach(); else ::close(cs);
    }
  });
  return true;
}

void TcpServer::stop() {
  if (!running.exchange(false)) return;
  if (listenSock != -1) { ::close(listenSock); listenSock = -1; }
  if (acceptThread.joinable()) acceptThread.join();
}

}  // namespace anyclick


