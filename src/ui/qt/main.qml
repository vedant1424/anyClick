import QtQuick 2.15
import QtQuick.Controls 2.15
import anyclick 1.0

// Entry point type for module-based loading
pragma ComponentBehavior: Bound
ApplicationWindow {
  id: win
  width: 600
  height: 420
  visible: true
  title: "anyClick"

  header: ToolBar {
    Row {
      spacing: 12
      anchors.verticalCenter: parent.verticalCenter
      CheckBox { id: hostToggle; text: "Host"; onCheckedChanged: appController.setHostMode(checked) }
      Button { text: "Discover"; onClicked: appController.startDiscovery() }
      Label { text: appController.status }
      Label { text: appController.connectionState }
      Label { text: appController.rttMs >= 0 ? (appController.rttMs + " ms") : "" }
      Button { text: "Retry now"; onClicked: appController.retryNow() }
      Button { text: "Settings"; onClicked: settingsDialog.open() }
      Button { text: "Layout"; onClicked: layoutDialog.open() }
    }
  }

  ListView {
    id: list
    anchors.fill: parent
    anchors.margins: 12
    model: deviceListModel
    delegate: Rectangle {
      width: list.width
      height: 48
      color: index % 2 ? "#111420" : "#0e1020"
      radius: 6
      Row {
        anchors.verticalCenter: parent.verticalCenter
        spacing: 12
        Label { text: name; color: "#e0e0e0" }
        Label { text: host + ":" + port; color: "#a0a0a0" }
        Button { text: "Connect"; onClicked: {
            appController.connectTo(host, port)
            pairingDialog.deviceId = name
            pairingDialog.open()
        } }
      }
    }
  }

  // Track pointer movement for edge switching (feature-flagged)
  MouseArea {
    anchors.fill: parent
    hoverEnabled: true
    propagateComposedEvents: true
    onPositionChanged: {
      if (!appController.edgeSwitchEnabled) return
      const active = appController.activeDeviceId
      if (!active || active.length === 0) return
      const left = topology.leftNeighborOf(active)
      const right = topology.rightNeighborOf(active)
      edge.onPointerMoved(mouse.x, mouse.y, win.width, win.height, active, left, right)
    }
    onClicked: (mouse) => { mouse.accepted = false }
  }

  Dialog {
    id: pairingDialog
    modal: true
    title: "Pairing"
    standardButtons: Dialog.Ok | Dialog.Cancel
    property string deviceId: ""
    property string errorText: ""
    Timer {
      id: pairingTimeout
      interval: 15000; running: false; repeat: false
      onTriggered: { pairingDialog.errorText = "Timeout. Ensure both devices are on the same network." }
    }
    Column {
      spacing: 8
      anchors.margins: 12
      anchors.fill: parent
      Label { text: "Enter PIN for " + pairingDialog.deviceId }
      TextField { id: pinField; placeholderText: "123456"; inputMethodHints: Qt.ImhDigitsOnly }
      Label { text: "Security: First connect pins the peer key (TOFU)."; wrapMode: Text.WordWrap }
      Label { visible: pairingDialog.errorText.length>0; color: "#ff6666"; text: pairingDialog.errorText; wrapMode: Text.WordWrap }
    }
    onOpened: { pairingDialog.errorText = ""; pairingTimeout.restart() }
    onAccepted: { appController.beginPairing(deviceId, pinField.text); pairingTimeout.restart() }
  }

  PermissionsController {
    id: perms
  }

  footer: Rectangle {
    height: 36
    width: parent.width
    color: perms.accessibilityEnabled ? "#103510" : "#351010"
    Row {
      anchors.centerIn: parent
      spacing: 8
      Label { text: perms.accessibilityEnabled ? "Accessibility enabled" : "Accessibility disabled for input capture" }
      Button { visible: !perms.accessibilityEnabled; text: "Enable"; onClicked: perms.openAccessibilitySettings() }
      Button { text: "Refresh"; onClicked: perms.refresh() }
    }
  }

  Dialog {
    id: settingsDialog
    modal: true
    title: "Settings"
    standardButtons: Dialog.Close
    width: 500; height: 320
    Column {
      anchors.fill: parent
      anchors.margins: 12
      spacing: 8
      Label { text: "Paired devices"; font.bold: true }
      ListView {
        id: pairedList
        height: 220
        model: pairedModel
        delegate: Rectangle {
          width: parent.width; height: 44; color: index%2?"#151515":"#101010"
          Row {
            anchors.verticalCenter: parent.verticalCenter
            spacing: 12
            Label { text: deviceId; color: "#e0e0e0" }
            Label { text: keyHex.length>0 ? ("Pinned: " + keyHex) : "Not verified"; color: "#a0a0a0" }
            Button { text: "Forget"; onClicked: pairedModel.forgetDevice(deviceId) }
          }
        }
      }
      Row { spacing: 8; Button { text: "Refresh"; onClicked: pairedModel.refresh() } }
    }
  }

  PairedDevicesModel { id: pairedModel }
  TopologyModel { id: topology }
  EdgeSwitchController {
    id: edge
    enabled: appController.edgeSwitchEnabled
    onShouldSwitchTo: appController.setActive(deviceId)
  }

  Dialog {
    id: layoutDialog
    modal: true
    title: "Layout"
    standardButtons: Dialog.Close
    width: 640; height: 360
    Column {
      anchors.fill: parent
      anchors.margins: 12
      spacing: 8
      Row {
        spacing: 12
        CheckBox { text: "Enable edge switch"; checked: appController.edgeSwitchEnabled; onToggled: appController.edgeSwitchEnabled = checked }
        Label { text: "Threshold" }
        SpinBox { from: 1; to: 64; value: edge.thresholdPx; onValueChanged: edge.thresholdPx = value }
        Label { text: "Delay(ms)" }
        SpinBox { from: 0; to: 2000; value: edge.switchDelayMs; onValueChanged: edge.switchDelayMs = value }
        Label { text: "Cooldown(ms)" }
        SpinBox { from: 0; to: 5000; value: edge.cooldownMs; onValueChanged: edge.cooldownMs = value }
      }
      ListView {
        id: topoView
        height: 220
        orientation: ListView.Horizontal
        model: topology
        delegate: Rectangle {
          width: 140; height: 100; radius: 8
          color: isActive?"#3050a0": (isConnected?"#204020":"#402020")
          border.color: "#606060"; border.width: 1
          Text { anchors.centerIn: parent; text: name; color: "white" }
          Drag.active: dragHandler.active
          Drag.hotSpot.x: width/2; Drag.hotSpot.y: height/2
          DragHandler { id: dragHandler }
          states: [
            State { when: dragHandler.active; PropertyChanges { target: parent; scale: 1.05 } }
          ]
          // onDragActiveChanged: if (!dragHandler.active) { /* reordering not implemented in MVP drag */ }
          MouseArea { anchors.fill: parent; onClicked: appController.setActive(deviceId) }
        }
      }
    }
  }
}


