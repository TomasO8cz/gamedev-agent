// CLAUDE System Monitor: live CPU, memory, disk, network, GPU, temperatures
// and a process list. Sampling runs in the backend every 2 s, only while the
// window is visible.
import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami
import org.claudeos.ui

Kirigami.ApplicationWindow {
    id: root
    title: appTitle
    width: Kirigami.Units.gridUnit * 60
    height: Kirigami.Units.gridUnit * 40
    minimumWidth: Kirigami.Units.gridUnit * 32
    minimumHeight: Kirigami.Units.gridUnit * 24

    Api { id: api; onError: message => root.showPassiveNotification(message, "long") }

    property var s: ({})
    property var procs: []
    property string sortKey: "cpu"
    property bool sampling: false

    function poll() {
        if (sampling) return
        sampling = true
        api.call("monitor.sample", {}, v => { s = v; sampling = false }, () => sampling = false)
        api.call("monitor.processes", { sort: sortKey, limit: 80 }, v => procs = v)
    }
    Timer { interval: 2000; repeat: true; triggeredOnStart: true; running: root.visible && root.visibility !== Window.Minimized; onTriggered: root.poll() }

    pageStack.initialPage: Kirigami.ScrollablePage {
        title: qsTr("Overview")
        actions: [
            Kirigami.Action { text: qsTr("System info"); icon.name: "help-about"; onTriggered: api.call("launch", { app: "org.claudeos.settings" }) }
        ]
        ColumnLayout {
            spacing: Kirigami.Units.largeSpacing
            GridLayout {
                Layout.fillWidth: true
                columns: width > Kirigami.Units.gridUnit * 44 ? 4 : 2
                columnSpacing: Kirigami.Units.largeSpacing
                rowSpacing: Kirigami.Units.largeSpacing
                StatTile {
                    label: qsTr("Processor")
                    value: root.s.cpu !== undefined ? Fmt.pct(root.s.cpu) : "…"
                    detail: root.s.load ? qsTr("load %1").arg(root.s.load[0].toFixed(2)) + (root.s.cpu_freq_mhz ? qsTr(", %1 GHz").arg((root.s.cpu_freq_mhz / 1000).toFixed(2)) : "") : ""
                    fraction: root.s.cpu !== undefined ? root.s.cpu / 100 : -1
                }
                StatTile {
                    label: qsTr("Memory")
                    value: root.s.memory ? Fmt.bytes(root.s.memory.used) : "…"
                    detail: root.s.memory ? qsTr("of %1").arg(Fmt.bytes(root.s.memory.total)) : ""
                    fraction: root.s.memory ? root.s.memory.used / root.s.memory.total : -1
                }
                StatTile {
                    label: qsTr("Disk")
                    value: root.s.disk_usage ? qsTr("%1 free").arg(Fmt.bytes(root.s.disk_usage.free)) : "…"
                    detail: root.s.rates ? qsTr("read %1, write %2").arg(Fmt.rate(root.s.rates.disk_read)).arg(Fmt.rate(root.s.rates.disk_write)) : ""
                    fraction: root.s.disk_usage ? root.s.disk_usage.percent / 100 : -1
                }
                StatTile {
                    label: qsTr("Network")
                    value: root.s.rates ? "↓ " + Fmt.rate(root.s.rates.net_rx) : "…"
                    detail: root.s.rates ? "↑ " + Fmt.rate(root.s.rates.net_tx) : ""
                }
                Repeater {
                    model: root.s.gpus || []
                    delegate: StatTile {
                        required property var modelData
                        label: modelData.name || qsTr("Graphics")
                        value: modelData.busy !== undefined && modelData.busy !== null ? Fmt.pct(modelData.busy) : qsTr("n/a")
                        detail: [modelData.celsius ? modelData.celsius + " °C" : "",
                                 modelData.vram_used_mib ? qsTr("VRAM %1 / %2 MiB").arg(modelData.vram_used_mib).arg(modelData.vram_total_mib) : "",
                                 modelData.watts ? modelData.watts.toFixed(0) + " W" : ""].filter(x => x).join(" · ")
                        fraction: modelData.busy !== undefined && modelData.busy !== null ? modelData.busy / 100 : -1
                    }
                }
                StatTile {
                    visible: !!root.s.battery
                    label: qsTr("Battery")
                    value: root.s.battery ? Fmt.pct(root.s.battery.percent) : ""
                    detail: root.s.battery ? (root.s.battery.plugged ? qsTr("plugged in") : qsTr("on battery")) : ""
                    fraction: root.s.battery ? root.s.battery.percent / 100 : -1
                }
                StatTile {
                    visible: (root.s.temperatures || []).length > 0
                    label: qsTr("Temperatures")
                    value: (root.s.temperatures || []).length ? Math.max.apply(null, root.s.temperatures.map(t => t.celsius)).toFixed(0) + " °C" : ""
                    detail: (root.s.temperatures || []).slice(0, 3).map(t => t.sensor + " " + t.celsius.toFixed(0) + "°").join(", ")
                }
            }

            RowLayout {
                Layout.fillWidth: true
                Kirigami.Heading { level: 2; text: qsTr("Processes"); Layout.fillWidth: true }
                QQC2.Label { text: qsTr("Sort by") }
                QQC2.ComboBox {
                    id: sortBox
                    model: [qsTr("CPU"), qsTr("Memory"), qsTr("Name")]
                    readonly property var keys: ["cpu", "memory", "name"]
                    onActivated: idx => { root.sortKey = keys[idx]; root.poll() }
                }
            }
            Repeater {
                model: root.procs
                delegate: QQC2.ItemDelegate {
                    id: row
                    required property var modelData
                    Layout.fillWidth: true
                    contentItem: RowLayout {
                        QQC2.Label { text: row.modelData.name; Layout.fillWidth: true; elide: Text.ElideRight }
                        QQC2.Label { text: row.modelData.user; opacity: 0.7; Layout.preferredWidth: Kirigami.Units.gridUnit * 6; elide: Text.ElideRight }
                        QQC2.Label { text: Fmt.pct(row.modelData.cpu); horizontalAlignment: Text.AlignRight; Layout.preferredWidth: Kirigami.Units.gridUnit * 4 }
                        QQC2.Label { text: Fmt.bytes(row.modelData.rss); horizontalAlignment: Text.AlignRight; Layout.preferredWidth: Kirigami.Units.gridUnit * 5 }
                        QQC2.ToolButton {
                            icon.name: "process-stop"
                            visible: row.modelData.own === true
                            QQC2.ToolTip.text: qsTr("End process")
                            QQC2.ToolTip.visible: hovered
                            onClicked: api.call("monitor.end", { pid: row.modelData.pid }, () => root.poll())
                        }
                    }
                }
            }
        }
    }
}
