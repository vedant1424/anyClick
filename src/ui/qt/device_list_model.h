#pragma once
#include <QAbstractListModel>
#include <QtQml/qqmlregistration.h>
#include <vector>
#include <string>

namespace anyclick {

struct UiDevice {
  QString name;
  QString host;
  quint16 port;
};

class DeviceListModel : public QAbstractListModel {
  Q_OBJECT
  QML_ELEMENT
 public:
  enum Roles { NameRole = Qt::UserRole + 1, HostRole, PortRole };
  explicit DeviceListModel(QObject* parent = nullptr);
  int rowCount(const QModelIndex& parent = QModelIndex()) const override;
  QVariant data(const QModelIndex& index, int role) const override;
  QHash<int, QByteArray> roleNames() const override;

  Q_INVOKABLE void clear();
  void addOrUpdate(const QString& name, const QString& host, quint16 port);

 private:
  std::vector<UiDevice> devices;
};

}  // namespace anyclick


