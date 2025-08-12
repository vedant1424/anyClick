#include "session_manager.h"
#include "../common/logger.h"
#include "../protocol/framing.h"
#include <thread>
#include <chrono>
#include "paired_store.h"

namespace anyclick {

SessionManager::SessionManager(std::unique_ptr<Transport> controlTransport,
                               std::unique_ptr<Transport> mouseTransport)
    : control(std::move(controlTransport)), mouse(std::move(mouseTransport)) {}

bool SessionManager::connectToPeer(const std::string& host, std::uint16_t controlPort, std::uint16_t mousePort) {
  bool ok1 = control->connect(host, controlPort);
  bool ok2 = mouse->connect(host, mousePort);
  Logger::get().log(LogLevel::Info, std::string("connectToPeer(") + host + ") control=" + (ok1?"ok":"fail") + ", mouse=" + (ok2?"ok":"fail"));
  lastHost = host; lastControlPort = controlPort; lastMousePort = mousePort;
  control->setReceiveCallback([this](const std::vector<std::uint8_t>& chunk){ onTcpReceive(chunk); });
  control->setClosedCallback([this](){ onTcpClosed(); });
  if (ok1 && ok2) {
    if (onConnected) onConnected();
  }
  return ok1 && ok2;
}

bool SessionManager::sendHandshake(const std::string& clientId, std::uint32_t version) {
  remote::Handshake hs;
  hs.set_client_id(clientId);
  hs.set_version(version);
  std::string payload;
  if (!hs.SerializeToString(&payload)) {
    Logger::get().log(LogLevel::Error, "Failed to serialize handshake");
    return false;
  }
  remote::Envelope env; env.mutable_handshake()->Swap(&hs);
  std::vector<std::uint8_t> framed;
  if (!wrapEnvelopeForControl(env, framed)) return false;
  return control->send(framed.data(), framed.size());
}

bool SessionManager::sendKeyboard(const remote::KeyboardEvent& ev) {
  remote::Envelope env; *env.mutable_key() = ev;
  std::vector<std::uint8_t> framed;
  if (!wrapEnvelopeForControl(env, framed)) return false;
  return control->send(framed.data(), framed.size());
}

bool SessionManager::sendMouse(const remote::MouseEvent& ev) {
  std::string payload; if (!ev.SerializeToString(&payload)) return false;
  auto pkt = framing::frameUdp(1 /*mouse*/, ev.seq(), payload);
  return mouse->send(pkt.data(), pkt.size());
}

bool SessionManager::beginPairingAsClient(const std::string& deviceId, const std::string& pin) {
  expectedPin = pin;
  pairedDeviceId = deviceId;
  myKeyPair = crypto::generateX25519KeyPair();
  remote::SessionHandshake hs;
  hs.set_device_id(deviceId);
  hs.set_proto_version(1);
  hs.set_pin(pin);
  hs.set_eph_pubkey(std::string(reinterpret_cast<const char*>(myKeyPair.publicKey.data()), myKeyPair.publicKey.size()));
  remote::Envelope env; *env.mutable_sess_handshake() = hs;
  std::string data; env.SerializeToString(&data);
  auto framed = framing::frameTcp(data);
  return control->send(framed.data(), framed.size());
}

void SessionManager::handleIncomingEnvelope(const remote::Envelope& env) {
  if (env.has_sess_handshake()) {
    // Server side: verify PIN, respond with accept and derive key
    const auto& hs = env.sess_handshake();
    // For MVP, accept any PIN if set; real flow would compare stored or UI-provided PIN
    if (hs.pin().empty()) {
      Logger::get().log(LogLevel::Warn, "PIN empty; rejecting");
      return;
    }
    // Generate our key pair and compute shared
    myKeyPair = crypto::generateX25519KeyPair();
    std::vector<std::uint8_t> peerPub(hs.eph_pubkey().begin(), hs.eph_pubkey().end());
    auto shared = crypto::computeSharedSecret(myKeyPair.privateKey, peerPub);
    auto key = crypto::hkdfSha256(shared, std::vector<std::uint8_t>(hs.pin().begin(), hs.pin().end()), 32);
    cryptoCtx.aesKey = key; cryptoCtx.established = true;
    remote::SessionAccept acc;
    acc.set_device_id("host");
    acc.set_eph_pubkey(std::string(reinterpret_cast<const char*>(myKeyPair.publicKey.data()), myKeyPair.publicKey.size()));
    remote::Envelope out; *out.mutable_sess_accept() = acc;
    std::string outData; out.SerializeToString(&outData);
    auto framed = framing::frameTcp(outData);
    control->send(framed.data(), framed.size());
    Logger::get().log(LogLevel::Info, "Session established (server)");
  } else if (env.has_sess_accept()) {
    // Client side: derive key from server pub
    const auto& acc = env.sess_accept();
    std::vector<std::uint8_t> peerPub(acc.eph_pubkey().begin(), acc.eph_pubkey().end());
    // TOFU check: if we have a trusted key stored, verify match; otherwise store
    auto trustedHex = paired::loadPeerKeyHexForDevice(pairedDeviceId);
    auto toHex = [](const std::vector<std::uint8_t>& v){ static const char* hexd="0123456789abcdef"; std::string s; s.reserve(v.size()*2); for (auto b: v){ s.push_back(hexd[b>>4]); s.push_back(hexd[b&0xF]); } return s; };
    if (trustedHex) {
      if (*trustedHex != toHex(peerPub)) {
        Logger::get().log(LogLevel::Error, "Peer key mismatch; aborting session (possible MITM)");
        return;
      }
    } else {
      paired::savePeerKeyHexForDevice(pairedDeviceId, toHex(peerPub));
    }
    auto shared = crypto::computeSharedSecret(myKeyPair.privateKey, peerPub);
    auto key = crypto::hkdfSha256(shared, std::vector<std::uint8_t>(expectedPin.begin(), expectedPin.end()), 32);
    cryptoCtx.aesKey = key; cryptoCtx.established = true;
    Logger::get().log(LogLevel::Info, "Session established (client)");
    // Persist PIN so future sessions can skip prompt
    paired::savePinForDevice(pairedDeviceId, expectedPin);
  }
}

void SessionManager::startHeartbeat() {
  std::thread([this]() {
    while (true) {
      std::this_thread::sleep_for(std::chrono::seconds(2));
      auto nowMs = std::chrono::duration_cast<std::chrono::milliseconds>(
                       std::chrono::steady_clock::now().time_since_epoch())
                       .count();
      remote::Envelope env; env.set_ping(static_cast<std::uint64_t>(nowMs));
      std::vector<std::uint8_t> framed;
      if (wrapEnvelopeForControl(env, framed)) control->send(framed.data(), framed.size());
      lastPingSentMs = nowMs;
      // Simple timeout check: if no pong for 10s, trigger reconnect
      if (lastPongMs.load() > 0 && (nowMs - lastPongMs.load()) > 10000) {
        Logger::get().log(LogLevel::Warn, "Ping timeout; reconnecting");
        onTcpClosed();
      }
    }
  }).detach();
}

void SessionManager::onTcpReceive(const std::vector<std::uint8_t>& data) {
  // accumulate and parse framed payloads
  static std::vector<std::uint8_t> acc;
  acc.insert(acc.end(), data.begin(), data.end());
  std::size_t offset = 0;
  while (true) {
    std::string payload;
    if (!framing::parseTcp(acc, offset, payload)) break;
    remote::Envelope env;
    if (!unwrapEnvelopeFromControl(payload, env)) continue;
    if (env.has_pong()) {
      auto nowMs = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
      auto rtt = nowMs - static_cast<long long>(env.pong());
      Logger::get().log(LogLevel::Info, "pong rtt ms=" + std::to_string(rtt));
      lastPongMs = nowMs;
      if (onRttUpdated) onRttUpdated(rtt);
    } else if (env.has_sess_handshake() || env.has_sess_accept()) {
      handleIncomingEnvelope(env);
    } else if (env.has_key()) {
      // Client receiving key is not expected; ignore for now
    }
  }
  if (offset > 0) {
    acc.erase(acc.begin(), acc.begin() + static_cast<std::ptrdiff_t>(offset));
  }
}

void SessionManager::onTcpClosed() {
  Logger::get().log(LogLevel::Warn, "TCP closed; scheduling reconnect");
  if (onDisconnected) onDisconnected();
  scheduleReconnect();
}

void SessionManager::scheduleReconnect() {
  int attempt = ++retryAttempt;
  int delayMs = std::min(30000, 1000 * (1 << std::min(attempt, 5))); // capped backoff
  if (onReconnectScheduled) onReconnectScheduled(delayMs);
  std::thread([this, delayMs]() {
    std::this_thread::sleep_for(std::chrono::milliseconds(delayMs));
    if (!lastHost.empty() && lastControlPort && lastMousePort) {
      Logger::get().log(LogLevel::Info, "Reconnecting...");
      connectToPeer(lastHost, lastControlPort, lastMousePort);
    }
  }).detach();
}

bool SessionManager::reconnectNow() {
  if (lastHost.empty() || !lastControlPort || !lastMousePort) return false;
  retryAttempt = 0;
  return connectToPeer(lastHost, lastControlPort, lastMousePort);
}

bool SessionManager::wrapEnvelopeForControl(const remote::Envelope& env, std::vector<std::uint8_t>& outFramed) {
  std::string plain;
  if (!env.SerializeToString(&plain)) return false;
  if (!cryptoCtx.established) {
    auto framed = framing::frameTcp(plain);
    outFramed.assign(framed.begin(), framed.end());
    return true;
  }
  std::vector<std::uint8_t> nonce, cipher;
  if (!crypto::aesGcmEncrypt(cryptoCtx.aesKey, std::vector<std::uint8_t>(plain.begin(), plain.end()), nonce, cipher)) return false;
  std::string blob;
  blob.reserve(1 + nonce.size() + cipher.size());
  blob.push_back(static_cast<char>(nonce.size()));
  blob.append(reinterpret_cast<const char*>(nonce.data()), nonce.size());
  blob.append(reinterpret_cast<const char*>(cipher.data()), cipher.size());
  remote::Envelope wrapper; wrapper.set_blob(blob);
  std::string wrapped; wrapper.SerializeToString(&wrapped);
  auto framed = framing::frameTcp(wrapped);
  outFramed.assign(framed.begin(), framed.end());
  return true;
}

bool SessionManager::unwrapEnvelopeFromControl(const std::string& inPayload, remote::Envelope& outEnv) {
  if (!cryptoCtx.established) {
    return outEnv.ParseFromString(inPayload);
  }
  remote::Envelope wrapper;
  if (!wrapper.ParseFromString(inPayload)) return false;
  if (!wrapper.has_blob()) return false;
  const std::string& blob = wrapper.blob();
  if (blob.size() < 1) return false;
  std::size_t nlen = static_cast<std::uint8_t>(blob[0]);
  if (blob.size() < 1 + nlen + 16) return false;
  std::vector<std::uint8_t> nonce(reinterpret_cast<const std::uint8_t*>(blob.data() + 1), reinterpret_cast<const std::uint8_t*>(blob.data() + 1 + nlen));
  std::vector<std::uint8_t> cipher(reinterpret_cast<const std::uint8_t*>(blob.data() + 1 + nlen), reinterpret_cast<const std::uint8_t*>(blob.data() + blob.size()));
  std::vector<std::uint8_t> plain;
  if (!crypto::aesGcmDecrypt(cryptoCtx.aesKey, nonce, cipher, plain)) return false;
  return outEnv.ParseFromArray(plain.data(), static_cast<int>(plain.size()));
}

}  // namespace anyclick


