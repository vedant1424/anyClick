#pragma once
#include <memory>
#include <string>
#include <vector>
#include <functional>
#include "../network/transport.h"
#include "../protocol/gen/remote_input.pb.h"
#include "crypto.h"

namespace anyclick {

class SessionManager {
 public:
  explicit SessionManager(std::unique_ptr<Transport> controlTransport,
                          std::unique_ptr<Transport> mouseTransport);

  bool connectToPeer(const std::string& host, std::uint16_t controlPort, std::uint16_t mousePort);
  bool sendHandshake(const std::string& clientId, std::uint32_t version);
  bool sendKeyboard(const remote::KeyboardEvent& ev);
  bool sendMouse(const remote::MouseEvent& ev);

  // Pairing / crypto
  bool beginPairingAsClient(const std::string& deviceId, const std::string& pin);
  void handleIncomingEnvelope(const remote::Envelope& env);
  void startHeartbeat();
  // Expose helpers to server handler
  bool wrapEnvelopeForControl(const remote::Envelope& env, std::vector<std::uint8_t>& outFramed);
  bool unwrapEnvelopeFromControl(const std::string& inPayload, remote::Envelope& outEnv);
  void onTcpReceive(const std::vector<std::uint8_t>& data);
  void onTcpClosed();
  void scheduleReconnect();
    bool reconnectNow();

    // UI callbacks
    std::function<void(long long /*rttMs*/)> onRttUpdated;
    std::function<void()> onConnected;
    std::function<void()> onDisconnected;
    std::function<void(int /*delayMs*/)> onReconnectScheduled;

 private:
  // Control-channel helpers (encryption-aware)

  std::unique_ptr<Transport> control;
  std::unique_ptr<Transport> mouse;
  crypto::KeyPair myKeyPair{};
  crypto::CryptoContext cryptoCtx{};
  std::string expectedPin;
  // reconnect info
  std::string lastHost;
  std::uint16_t lastControlPort = 0;
  std::uint16_t lastMousePort = 0;
  std::atomic<int> retryAttempt{0};
  std::atomic<long long> lastPingSentMs{0};
  std::atomic<long long> lastPongMs{0};
  std::string pairedDeviceId;
  std::vector<std::uint8_t> trustedPeerKey; // TOFU
};

}  // namespace anyclick


