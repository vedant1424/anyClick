#include "app_controller.h"

namespace anyclick {

AppController::AppController(DeviceListModel* m, QObject* parent)
    : QObject(parent), model(m) {
  discovery = createServiceDiscovery();
  auto control = std::make_unique<TcpChannel>();
  auto mouse = std::make_unique<UdpChannel>();
  session = std::make_unique<SessionManager>(std::move(control), std::move(mouse));
  stateText = "Disconnected";
  session->onConnected = [this]() {
    QMetaObject::invokeMethod(this, [this]() {
      stateText = "Connected";
      emit connectionStateChanged();
      session->startHeartbeat();
      statusText = ""; emit statusChanged();
    }, Qt::QueuedConnection);
  };
  session->onDisconnected = [this]() {
    QMetaObject::invokeMethod(this, [this]() {
      stateText = "Disconnected";
      emit connectionStateChanged();
    }, Qt::QueuedConnection);
  };
  session->onReconnectScheduled = [this](int delayMs) {
    QMetaObject::invokeMethod(this, [this, delayMs]() {
      stateText = QString("Reconnecting in %1 ms").arg(delayMs);
      emit connectionStateChanged();
    }, Qt::QueuedConnection);
  };
  session->onRttUpdated = [this](long long rtt) {
    QMetaObject::invokeMethod(this, [this, rtt]() {
      lastRttMs = static_cast<int>(rtt);
      emit rttUpdated();
    }, Qt::QueuedConnection);
  };
}

void AppController::startDiscovery() {
  if (!discovery) return;
  discovery->startBrowse([this](const DiscoveredDevice& d) {
    QMetaObject::invokeMethod(model, [this, d]() {
      model->addOrUpdate(QString::fromStdString(d.name), QString::fromStdString(d.host), d.port);
    }, Qt::QueuedConnection);
  });
}

void AppController::connectTo(const QString& host, quint16 port) {
  statusText = "Connecting..."; emit statusChanged();
  stateText = "Connecting"; emit connectionStateChanged();
  session->connectToPeer(host.toStdString(), port, port + 1);
}

void AppController::setHostMode(bool host) {
  hostMode = host; emit isHostChanged();
}

void AppController::retryNow() {
  if (!session) return;
  session->reconnectNow();
}

void AppController::beginPairing(const QString& deviceId, const QString& pin) {
  if (!session) return;
  session->beginPairingAsClient(deviceId.toStdString(), pin.toStdString());
}

void AppController::setActive(const QString& deviceId) {
  if (activeId == deviceId) return;
  activeId = deviceId;
  emit activeDeviceChanged();
}

}  // namespace anyclick


