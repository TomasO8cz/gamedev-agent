// A compact figure with a label and a usage bar, used by System Monitor and About.
import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami

Kirigami.AbstractCard {
    id: tile
    property string label
    property string value
    property string detail
    property real fraction: -1
    Layout.fillWidth: true
    Layout.minimumWidth: Kirigami.Units.gridUnit * 10
    contentItem: ColumnLayout {
        spacing: Kirigami.Units.smallSpacing
        QQC2.Label { text: tile.label; opacity: 0.7 }
        Kirigami.Heading { level: 2; text: tile.value; elide: Text.ElideRight; Layout.fillWidth: true }
        QQC2.ProgressBar {
            visible: tile.fraction >= 0
            from: 0; to: 1; value: Math.max(0, Math.min(1, tile.fraction))
            Layout.fillWidth: true
        }
        QQC2.Label {
            visible: tile.detail.length > 0
            text: tile.detail; opacity: 0.7; elide: Text.ElideRight; Layout.fillWidth: true
            font: Kirigami.Theme.smallFont
        }
    }
}
