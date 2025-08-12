#pragma once
#include <QObject>
#include <QtQml/qqmlregistration.h>

namespace anyclick {

class PermissionsController : public QObject {
  Q_OBJECT
  QML_ELEMENT
  Q_PROPERTY(bool accessibilityEnabled READ accessibilityEnabled NOTIFY accessibilityChanged)
 public:
  explicit PermissionsController(QObject* parent = nullptr);
  Q_INVOKABLE void refresh();
  Q_INVOKABLE void openAccessibilitySettings();
  bool accessibilityEnabled() const { return accessibilityGranted; }

 signals:
  void accessibilityChanged();

 private:
  bool accessibilityGranted = false;
};

}  // namespace anyclick



