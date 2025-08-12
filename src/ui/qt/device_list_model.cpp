#include "device_list_model.h"

namespace anyclick {

DeviceListModel::DeviceListModel(QObject* parent) : QAbstractListModel(parent) {}

int DeviceListModel::rowCount(const QModelIndex& parent) const {
  if (parent.isValid()) return 0;
  return static_cast<int>(devices.size());
}

QVariant DeviceListModel::data(const QModelIndex& index, int role) const {
  if (!index.isValid() || index.row() < 0 || index.row() >= rowCount()) return {};
  const auto& d = devices[static_cast<std::size_t>(index.row())];
  switch (role) {
    case NameRole: return d.name;
    case HostRole: return d.host;
    case PortRole: return d.port;
  }
  return {};
}

QHash<int, QByteArray> DeviceListModel::roleNames() const {
  return {
    {NameRole, "name"},
    {HostRole, "host"},
    {PortRole, "port"},
  };
}

void DeviceListModel::clear() {
  beginResetModel();
  devices.clear();
  endResetModel();
}

void DeviceListModel::addOrUpdate(const QString& name, const QString& host, quint16 port) {
  for (std::size_t i = 0; i < devices.size(); ++i) {
    if (devices[i].host == host) {
      devices[i].name = name;
      devices[i].port = port;
      emit dataChanged(index(static_cast<int>(i), 0), index(static_cast<int>(i), 0));
      return;
    }
  }
  beginInsertRows(QModelIndex(), rowCount(), rowCount());
  devices.push_back({name, host, port});
  endInsertRows();
}

}  // namespace anyclick


