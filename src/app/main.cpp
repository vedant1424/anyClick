#include <iostream>
#include "../network/tcp_channel.h"
#include "../network/udp_channel.h"
#include "../session/session_manager.h"
#include "../session/pairing.h"
#include "../discovery/service_discovery.h"
#include "../input/input_capture/input_capture.h"
#include "../input/input_inject/input_inject.h"
#include "../network/tcp_server.h"
#include "../network/udp_server.h"
#include "../input/input_capture/factory.h"
#include "../input/input_inject/factory.h"
#include "../session/paired_store.h"
#include <cstring>
#include <sys/socket.h>
#include <unistd.h>

int main(int argc, char** argv) {
  std::cout << "anyClick skeleton build OK" << std::endl;
  bool isHost = false;
  std::string targetHost = "127.0.0.1";
  std::uint16_t controlPort = 5555;
  std::uint16_t mousePort = 5556;
  for (int i = 1; i < argc; ++i) {
    if (std::strcmp(argv[i], "--host") == 0) isHost = true;
    else if (std::strcmp(argv[i], "--client") == 0) isHost = false;
    else if (std::strcmp(argv[i], "--target") == 0 && i + 1 < argc) targetHost = argv[++i];
    else if (std::strcmp(argv[i], "--control-port") == 0 && i + 1 < argc) controlPort = static_cast<std::uint16_t>(std::stoi(argv[++i]));
    else if (std::strcmp(argv[i], "--mouse-port") == 0 && i + 1 < argc) mousePort = static_cast<std::uint16_t>(std::stoi(argv[++i]));
  }
  auto control = std::make_unique<anyclick::TcpChannel>();
  auto mouse = std::make_unique<anyclick::UdpChannel>();
  anyclick::SessionManager session(std::move(control), std::move(mouse));
  auto pairing = anyclick::Pairing::beginEphemeralPairing();
  std::cout << "Pairing PIN: " << pairing.displayToken << std::endl;
  auto discovery = anyclick::createServiceDiscovery();
  if (discovery) {
    if (isHost) {
      discovery->registerService("anyclick-host", controlPort);
    } else {
      discovery->startBrowse([&](const anyclick::DiscoveredDevice& d) {
        std::cout << "Found device: " << d.name << " @ " << d.host << ":" << d.port << std::endl;
        static bool connected = false;
        if (!connected) { connected = true; session.connectToPeer(d.host, controlPort, mousePort); }
      });
    }
  }

  anyclick::TcpServer server;
  anyclick::UdpServer mouseServer;
  if (isHost) {
    auto injector = anyclick::createInputInject();
    server.start(controlPort, [&](int clientSock){
      // Minimal framed reader: length prefix + Envelope
      std::vector<std::uint8_t> buf(4096);
      while (true) {
        std::uint8_t lenbuf[4]; ssize_t n = ::recv(clientSock, lenbuf, 4, 0);
        if (n != 4) break;
        std::uint32_t len = (lenbuf[0]<<24)|(lenbuf[1]<<16)|(lenbuf[2]<<8)|lenbuf[3];
        if (len == 0 || len > 1<<20) break;
        if (buf.size() < len) buf.resize(len);
        std::size_t recvd = 0;
        while (recvd < len) {
          ssize_t m = ::recv(clientSock, buf.data() + recvd, len - recvd, 0);
          if (m <= 0) { n = m; break; }
          recvd += static_cast<std::size_t>(m);
        }
        n = static_cast<ssize_t>(recvd);
        if (n != static_cast<ssize_t>(len)) break;
        remote::Envelope env; if (!session.unwrapEnvelopeFromControl(std::string(reinterpret_cast<const char*>(buf.data()), len), env)) continue;
        if (env.has_key() && injector) {
          anyclick::KeyEvent kev{}; kev.scancode = env.key().scancode(); kev.isDown = env.key().down();
          injector->key(kev);
        }
        if (env.has_sess_handshake()) {
          // Forward to session manager for crypto establishment
          session.handleIncomingEnvelope(env);
        }
        if (env.has_ping()) {
          remote::Envelope pong; pong.set_pong(env.ping());
          std::vector<std::uint8_t> framed;
          if (session.wrapEnvelopeForControl(pong, framed)) ::send(clientSock, framed.data(), framed.size(), 0);
        }
      }
      ::close(clientSock);
    });
    auto injRaw = injector.get();
    mouseServer.start(mousePort, [injRaw](const unsigned char* data, std::size_t size){
      if (!injRaw || size < 12) return;
      if (!(data[0]==0xAC && data[1]==0xAC)) return;
      std::string payload(reinterpret_cast<const char*>(data+12), size-12);
      remote::MouseEvent ev; if (!ev.ParseFromString(payload)) return;
      injRaw->moveMouseRelative(ev.dx(), ev.dy());
    });
  }
  if (!isHost) {
    session.connectToPeer(targetHost, controlPort, mousePort);
    // Pairing handshake
    // Load stored PIN if available
    auto stored = anyclick::paired::loadPinForDevice("client-mac");
    const std::string pinToUse = stored ? *stored : pairing.displayToken;
    if (stored) std::cout << "Using stored PIN for pairing" << std::endl;
    else std::cout << "Pairing PIN: " << pinToUse << std::endl;
    session.beginPairingAsClient("client-mac", pinToUse);
    session.startHeartbeat();
    auto capture = anyclick::createInputCapture();
    if (capture) {
      capture->onMouseMove([&](const anyclick::MouseMoveEvent& e){
        remote::MouseEvent me; me.set_seq(0); me.set_mode(e.isAbsolute ? remote::MouseEvent_Mode_ABSOLUTE : remote::MouseEvent_Mode_RELATIVE);
        if (e.isAbsolute) { me.set_x(e.x); me.set_y(e.y); } else { me.set_dx(e.dx); me.set_dy(e.dy); }
        session.sendMouse(me);
      });
      capture->onKey([&](const anyclick::KeyEvent& e){
        remote::KeyboardEvent ke; ke.set_scancode(e.scancode); ke.set_down(e.isDown); ke.set_modifiers(e.modifiers);
        session.sendKeyboard(ke);
      });
      capture->start();
    }
  }
  return 0;
}


