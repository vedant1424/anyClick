#include "udp_server.h"
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <vector>

namespace anyclick {

UdpServer::~UdpServer() { stop(); }

bool UdpServer::start(std::uint16_t port, PacketHandler handler) {
  sockaddr_in6 addr{}; addr.sin6_family = AF_INET6; addr.sin6_addr = in6addr_any; addr.sin6_port = htons(port);
  sockfd = ::socket(AF_INET6, SOCK_DGRAM, 0);
  if (sockfd < 0) return false;
  int yes = 1; setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));
  if (::bind(sockfd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0) { ::close(sockfd); sockfd = -1; return false; }
  running = true;
  recvThread = std::thread([this, handler]() {
    std::vector<unsigned char> buf(4096);
    while (running.load()) {
      ssize_t n = ::recv(sockfd, buf.data(), buf.size(), 0);
      if (n <= 0) break;
      if (handler) handler(buf.data(), static_cast<std::size_t>(n));
    }
  });
  return true;
}

void UdpServer::stop() {
  if (!running.exchange(false)) return;
  if (sockfd != -1) { ::close(sockfd); sockfd = -1; }
  if (recvThread.joinable()) recvThread.join();
}

}  // namespace anyclick


