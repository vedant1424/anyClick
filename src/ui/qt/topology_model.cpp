#include "topology_model.h"

namespace anyclick {

TopologyModel::TopologyModel(QObject* parent) : QAbstractListModel(parent) {}

int TopologyModel::rowCount(const QModelIndex& parent) const {
  if (parent.isValid()) return 0;
  return static_cast<int>(entries.size());
}

QVariant TopologyModel::data(const QModelIndex& index, int role) const {
  if (!index.isValid() || index.row() < 0 || index.row() >= rowCount()) return {};
  const auto& e = entries[static_cast<std::size_t>(index.row())];
  switch (role) {
    case DeviceIdRole: return e.deviceId;
    case NameRole: return e.name;
    case ConnectedRole: return e.isConnected;
    case ActiveRole: return e.isActive;
  }
  return {};
}

QHash<int, QByteArray> TopologyModel::roleNames() const {
  return {
    {DeviceIdRole, "deviceId"},
    {NameRole, "name"},
    {ConnectedRole, "isConnected"},
    {ActiveRole, "isActive"},
  };
}

void TopologyModel::addOrUpdate(const QString& deviceId, const QString& name, bool connected) {
  for (std::size_t i = 0; i < entries.size(); ++i) {
    if (entries[i].deviceId == deviceId) {
      entries[i].name = name;
      entries[i].isConnected = connected;
      emit dataChanged(index(static_cast<int>(i), 0), index(static_cast<int>(i), 0));
      return;
    }
  }
  beginInsertRows(QModelIndex(), rowCount(), rowCount());
  entries.push_back({deviceId, name, connected, false});
  endInsertRows();
}

void TopologyModel::setActive(const QString& deviceId) {
  for (std::size_t i = 0; i < entries.size(); ++i) {
    bool newActive = (entries[i].deviceId == deviceId);
    if (entries[i].isActive != newActive) {
      entries[i].isActive = newActive;
      emit dataChanged(index(static_cast<int>(i), 0), index(static_cast<int>(i), 0));
    }
  }
}

void TopologyModel::moveDevice(int from, int to) {
  if (from < 0 || to < 0 || from >= rowCount() || to >= rowCount() || from == to) return;
  beginMoveRows(QModelIndex(), from, from, QModelIndex(), (from < to) ? to + 1 : to);
  auto entry = entries[static_cast<std::size_t>(from)];
  entries.erase(entries.begin() + from);
  entries.insert(entries.begin() + to, entry);
  endMoveRows();
}

QString TopologyModel::leftNeighborOf(const QString& deviceId) const {
  for (int i = 0; i < rowCount(); ++i) {
    if (entries[static_cast<std::size_t>(i)].deviceId == deviceId) {
      int j = (i - 1 + rowCount()) % rowCount();
      return entries[static_cast<std::size_t>(j)].deviceId;
    }
  }
  return {};
}

QString TopologyModel::rightNeighborOf(const QString& deviceId) const {
  for (int i = 0; i < rowCount(); ++i) {
    if (entries[static_cast<std::size_t>(i)].deviceId == deviceId) {
      int j = (i + 1) % rowCount();
      return entries[static_cast<std::size_t>(j)].deviceId;
    }
  }
  return {};
}

QString TopologyModel::currentActive() const {
  for (const auto& e : entries) if (e.isActive) return e.deviceId;
  return {};
}

}  // namespace anyclick



