#pragma once
#include <QAbstractListModel>
#include <QtQml/qqmlregistration.h>
#include <vector>
#include <string>

namespace anyclick {

struct PairedEntry {
  QString deviceId;
  QString pin;
  QString keyHex;
};

class PairedDevicesModel : public QAbstractListModel {
  Q_OBJECT
  QML_ELEMENT
 public:
  enum Roles { DeviceIdRole = Qt::UserRole + 1, PinRole, KeyHexRole };
  explicit PairedDevicesModel(QObject* parent = nullptr);
  int rowCount(const QModelIndex& parent = QModelIndex()) const override;
  QVariant data(const QModelIndex& index, int role) const override;
  QHash<int, QByteArray> roleNames() const override;

  Q_INVOKABLE void refresh();
  Q_INVOKABLE void forgetDevice(const QString& deviceId);

 private:
  std::vector<PairedEntry> entries;
};

}  // namespace anyclick



