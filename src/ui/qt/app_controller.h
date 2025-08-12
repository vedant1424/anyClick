#pragma once
#include <QObject>
#include <QtQml/qqmlregistration.h>
#include "device_list_model.h"
#include "../../discovery/service_discovery.h"
#include "../../session/session_manager.h"
#include "../../network/tcp_channel.h"
#include "../../network/udp_channel.h"

namespace anyclick {

class AppController : public QObject {
  Q_OBJECT
  QML_ELEMENT
  QML_UNCREATABLE("Use context property 'appController' from C++")
  Q_PROPERTY(bool isHost READ isHost WRITE setIsHost NOTIFY isHostChanged)
  Q_PROPERTY(QString status READ status NOTIFY statusChanged)
  Q_PROPERTY(QString connectionState READ connectionState NOTIFY connectionStateChanged)
  Q_PROPERTY(int rttMs READ rttMs NOTIFY rttUpdated)
  Q_PROPERTY(QString activeDeviceId READ activeDeviceId NOTIFY activeDeviceChanged)
  Q_PROPERTY(bool edgeSwitchEnabled READ edgeSwitchEnabled WRITE setEdgeSwitchEnabled NOTIFY edgeSwitchEnabledChanged)
 public:
  explicit AppController(DeviceListModel* model, QObject* parent = nullptr);
  Q_INVOKABLE void startDiscovery();
  Q_INVOKABLE void connectTo(const QString& host, quint16 port);
  Q_INVOKABLE void beginPairing(const QString& deviceId, const QString& pin);
  Q_INVOKABLE void setHostMode(bool host);
  Q_INVOKABLE void retryNow();
  Q_INVOKABLE void setActive(const QString& deviceId);
  bool isHost() const { return hostMode; }
  void setIsHost(bool v) { if (hostMode==v) return; hostMode=v; emit isHostChanged(); }
  QString status() const { return statusText; }
  QString connectionState() const { return stateText; }
  int rttMs() const { return lastRttMs; }
  QString activeDeviceId() const { return activeId; }
  bool edgeSwitchEnabled() const { return edgeEnabled; }
  void setEdgeSwitchEnabled(bool v) { if (edgeEnabled==v) return; edgeEnabled=v; emit edgeSwitchEnabledChanged(); }

 signals:
  void isHostChanged();
  void statusChanged();
  void connectionStateChanged();
  void rttUpdated();
  void activeDeviceChanged();
  void edgeSwitchEnabledChanged();

 private:
  DeviceListModel* model;
  std::unique_ptr<ServiceDiscovery> discovery;
  std::unique_ptr<SessionManager> session;
  bool hostMode = false;
  QString statusText;
  QString stateText;
  int lastRttMs = -1;
  QString activeId;
  bool edgeEnabled = false;
};

}  // namespace anyclick


