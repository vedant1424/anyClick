#pragma once
#include <QObject>
#include <QtQml/qqmlregistration.h>

namespace anyclick {

class EdgeSwitchController : public QObject {
  Q_OBJECT
  QML_ELEMENT
  Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY enabledChanged)
  Q_PROPERTY(int thresholdPx READ thresholdPx WRITE setThresholdPx NOTIFY thresholdPxChanged)
  Q_PROPERTY(int switchDelayMs READ switchDelayMs WRITE setSwitchDelayMs NOTIFY switchDelayMsChanged)
  Q_PROPERTY(int cooldownMs READ cooldownMs WRITE setCooldownMs NOTIFY cooldownMsChanged)
 public:
  explicit EdgeSwitchController(QObject* parent = nullptr);

  bool enabled() const { return isEnabled; }
  void setEnabled(bool v) { if (isEnabled==v) return; isEnabled=v; emit enabledChanged(); }

  int thresholdPx() const { return threshold; }
  void setThresholdPx(int v) { if (threshold==v) return; threshold=v; emit thresholdPxChanged(); }

  int switchDelayMs() const { return delayMs; }
  void setSwitchDelayMs(int v) { if (delayMs==v) return; delayMs=v; emit switchDelayMsChanged(); }

  int cooldownMs() const { return cooldown; }
  void setCooldownMs(int v) { if (cooldown==v) return; cooldown=v; emit cooldownMsChanged(); }

  Q_INVOKABLE void onPointerMoved(int x, int y, int width, int height, const QString& activeDeviceId,
                                  const QString& leftNeighbor, const QString& rightNeighbor);
  Q_INVOKABLE void resetCooldown();

 signals:
  void enabledChanged();
  void thresholdPxChanged();
  void switchDelayMsChanged();
  void cooldownMsChanged();
  void shouldSwitchTo(const QString& deviceId);

 private:
  bool isEnabled = false;
  int threshold = 8;
  int delayMs = 200;
  int cooldown = 800;
  long long lastSwitchMs = 0;
};

}  // namespace anyclick



