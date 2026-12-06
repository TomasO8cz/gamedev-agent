import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami

ColumnLayout {
    property alias title: heading.text
    property alias subtitle: sub.text
    spacing: Kirigami.Units.smallSpacing
    Layout.fillWidth: true
    Layout.bottomMargin: Kirigami.Units.largeSpacing
    Kirigami.Heading { id: heading; level: 1; Layout.fillWidth: true; wrapMode: Text.Wrap }
    QQC2.Label { id: sub; opacity: 0.75; Layout.fillWidth: true; wrapMode: Text.Wrap; visible: text.length > 0 }
}
