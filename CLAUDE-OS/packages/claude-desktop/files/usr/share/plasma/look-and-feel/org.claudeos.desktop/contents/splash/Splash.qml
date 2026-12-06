// CLAUDE OS session splash (KSplash), shown while Plasma starts after login.
import QtQuick

Rectangle {
    id: root
    color: "#0B0F17"
    property int stage   // set by KSplash, 1..6

    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0.0; color: "#0B0F17" }
            GradientStop { position: 1.0; color: "#121826" }
        }
    }

    Column {
        anchors.centerIn: parent
        spacing: 28

        Image {
            id: logo
            anchors.horizontalCenter: parent.horizontalCenter
            source: "images/logo.png"
            sourceSize.width: 112
            sourceSize.height: 112
            opacity: 0
            Component.onCompleted: opacity = 1
            Behavior on opacity { NumberAnimation { duration: 400; easing.type: Easing.OutCubic } }
        }

        Rectangle {   // progress track
            anchors.horizontalCenter: parent.horizontalCenter
            width: 168; height: 4; radius: 2
            color: "#1A2232"
            Rectangle {
                width: parent.width * Math.min(1, root.stage / 6)
                height: parent.height; radius: 2
                color: "#3B82F6"
                Behavior on width { NumberAnimation { duration: 300; easing.type: Easing.OutCubic } }
            }
        }
    }
}
