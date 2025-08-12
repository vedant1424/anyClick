#pragma once
#include <QAbstractListModel>
#include <QtQml/qqmlregistration.h>
#include <vector>

namespace anyclick {

struct TopologyEntry {
  QString deviceId;   // e.g., host:port or persistent ID
  QString name;
  bool isConnected = false;
  bool isActive = false;
};

class TopologyModel : public QAbstractListModel {
  Q_OBJECT
  QML_ELEMENT
 public:
  enum Roles { DeviceIdRole = Qt::UserRole + 1, NameRole, ConnectedRole, ActiveRole };
  explicit TopologyModel(QObject* parent = nullptr);
  int rowCount(const QModelIndex& parent = QModelIndex()) const override;
  QVariant data(const QModelIndex& index, int role) const override;
  QHash<int, QByteArray> roleNames() const override;

  Q_INVOKABLE void addOrUpdate(const QString& deviceId, const QString& name, bool connected);
  Q_INVOKABLE void setActive(const QString& deviceId);
  Q_INVOKABLE void moveDevice(int from, int to);
  Q_INVOKABLE QString leftNeighborOf(const QString& deviceId) const;
  Q_INVOKABLE QString rightNeighborOf(const QString& deviceId) const;
  Q_INVOKABLE QString currentActive() const;

 private:
  std::vector<TopologyEntry> entries;
};

}  // namespace anyclick



