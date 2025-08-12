#include "paired_devices_model.h"
#include "../../session/paired_store.h"

namespace anyclick {

PairedDevicesModel::PairedDevicesModel(QObject* parent) : QAbstractListModel(parent) {
  refresh();
}

int PairedDevicesModel::rowCount(const QModelIndex& parent) const {
  if (parent.isValid()) return 0;
  return static_cast<int>(entries.size());
}

QVariant PairedDevicesModel::data(const QModelIndex& index, int role) const {
  if (!index.isValid() || index.row() < 0 || index.row() >= rowCount()) return {};
  const auto& e = entries[static_cast<std::size_t>(index.row())];
  switch (role) {
    case DeviceIdRole: return e.deviceId;
    case PinRole: return e.pin;
    case KeyHexRole: return e.keyHex;
  }
  return {};
}

QHash<int, QByteArray> PairedDevicesModel::roleNames() const {
  return {
    {DeviceIdRole, "deviceId"},
    {PinRole, "pin"},
    {KeyHexRole, "keyHex"},
  };
}

void PairedDevicesModel::refresh() {
  beginResetModel();
  entries.clear();
  auto pins = paired::listPins();
  auto keys = paired::listPeerKeys();
  for (const auto& [id, pin] : pins) {
    QString hexStr;
    for (const auto& [kid, hex] : keys) {
      if (kid == id) { hexStr = QString::fromStdString(hex); break; }
    }
    entries.push_back({QString::fromStdString(id), QString::fromStdString(pin), hexStr});
  }
  endResetModel();
}

void PairedDevicesModel::forgetDevice(const QString& deviceId) {
  paired::removePinForDevice(deviceId.toStdString());
  paired::removePeerKeyHexForDevice(deviceId.toStdString());
  refresh();
}

}  // namespace anyclick



