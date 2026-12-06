// CLAUDE OS login screen (SDDM, Qt 6). Uses only QtQuick/QtQuick.Controls so it
// does not depend on Plasma being installed. SDDM provides: sddm, userModel,
// sessionModel, keyboard, config.
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root
    width: 1920
    height: 1080
    color: config.backgroundColor || "#0B0F17"

    readonly property color accent: config.accentColor || "#3B82F6"
    readonly property color surface: "#121826"
    readonly property color surfaceAlt: "#1A2232"
    readonly property color border: "#263042"
    readonly property color textColor: "#E6EDF7"
    readonly property color textMuted: "#93A1B5"
    readonly property string fontFamily: config.fontFamily || "Inter"
    property date now: new Date()
    property bool busy: false

    ListModel { id: users }
    Repeater {
        model: userModel
        delegate: Item {
            Component.onCompleted: users.append({ "login": model.name,
                                                  "display": model.realName || model.name })
        }
    }

    function currentLogin() {
        return users.count > 0 ? users.get(userBox.currentIndex).login : "";
    }
    function initialOf(i) {
        if (users.count === 0) return "?";
        var n = users.get(i).display;
        return n.length > 0 ? n.charAt(0).toUpperCase() : "?";
    }
    function doLogin() {
        if (busy || password.text.length === 0) return;
        busy = true;
        errorText.text = "";
        sddm.login(currentLogin(), password.text, sessionBox.currentIndex);
    }

    Connections {
        target: sddm
        function onLoginFailed() {
            root.busy = false;
            errorText.text = qsTr("Incorrect password. Please try again.");
            password.text = "";
            password.forceActiveFocus();
        }
    }

    Timer { interval: 1000; running: true; repeat: true; onTriggered: root.now = new Date() }

    Image {
        anchors.fill: parent
        source: config.background
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
    }
    Rectangle { anchors.fill: parent; color: "#0B0F17"; opacity: 0.35 }

    // ---- clock -----------------------------------------------------------
    Column {
        anchors.horizontalCenter: parent.horizontalCenter
        y: root.height * 0.13
        spacing: 4
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: Qt.formatTime(root.now, "hh:mm")
            color: root.textColor
            font.family: root.fontFamily; font.pixelSize: 96; font.weight: Font.Light
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: Qt.formatDate(root.now, "dddd d MMMM")
            color: root.textColor; opacity: 0.85
            font.family: root.fontFamily; font.pixelSize: 22
        }
    }

    // ---- login card ------------------------------------------------------
    Rectangle {
        id: card
        width: 380
        height: form.implicitHeight + 56
        anchors.horizontalCenter: parent.horizontalCenter
        y: root.height * 0.42
        radius: 18
        color: root.surface
        opacity: 0.94
        border.color: root.border

        ColumnLayout {
            id: form
            anchors.fill: parent
            anchors.margins: 28
            spacing: 14

            Rectangle {   // avatar
                Layout.alignment: Qt.AlignHCenter
                width: 88; height: 88; radius: 44
                gradient: Gradient {
                    GradientStop { position: 0.0; color: "#60A5FA" }
                    GradientStop { position: 1.0; color: "#1D4ED8" }
                }
                Text {
                    anchors.centerIn: parent
                    text: root.initialOf(userBox.currentIndex)
                    color: "white"
                    font.family: root.fontFamily; font.pixelSize: 38; font.weight: Font.DemiBold
                }
            }

            ComboBox {   // user selection (shows the name when there is one user)
                id: userBox
                Layout.fillWidth: true
                model: users
                textRole: "display"
                currentIndex: Math.max(0, userModel.lastIndex)
                enabled: users.count > 1
                font.family: root.fontFamily; font.pixelSize: 20
                background: Item {}
                indicator: Item {}
                contentItem: Text {
                    text: userBox.displayText
                    color: root.textColor
                    horizontalAlignment: Text.AlignHCenter
                    font: userBox.font
                }
            }

            TextField {
                id: password
                Layout.fillWidth: true
                echoMode: TextInput.Password
                placeholderText: qsTr("Password")
                placeholderTextColor: root.textMuted
                color: root.textColor
                font.family: root.fontFamily; font.pixelSize: 15
                leftPadding: 14; rightPadding: 14; topPadding: 11; bottomPadding: 11
                enabled: !root.busy
                focus: true
                background: Rectangle {
                    radius: 10
                    color: root.surfaceAlt
                    border.width: password.activeFocus ? 2 : 1
                    border.color: password.activeFocus ? root.accent : root.border
                }
                Keys.onReturnPressed: root.doLogin()
                Keys.onEnterPressed: root.doLogin()
            }

            Text {
                visible: keyboard.capsLock
                text: qsTr("Caps Lock is on")
                color: "#F59E0B"
                font.family: root.fontFamily; font.pixelSize: 13
            }

            Button {
                id: loginButton
                Layout.fillWidth: true
                text: root.busy ? qsTr("Signing in…") : qsTr("Sign in")
                enabled: !root.busy && password.text.length > 0
                onClicked: root.doLogin()
                font.family: root.fontFamily; font.pixelSize: 15; font.weight: Font.DemiBold
                contentItem: Text {
                    text: loginButton.text
                    font: loginButton.font
                    color: "white"
                    opacity: loginButton.enabled ? 1 : 0.6
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                background: Rectangle {
                    implicitHeight: 42
                    radius: 10
                    color: loginButton.down ? "#1D4ED8" : (loginButton.hovered ? "#60A5FA" : root.accent)
                    opacity: loginButton.enabled ? 1 : 0.5
                }
            }

            Text {
                id: errorText
                Layout.fillWidth: true
                visible: text.length > 0
                color: "#EF4444"
                wrapMode: Text.WordWrap
                horizontalAlignment: Text.AlignHCenter
                font.family: root.fontFamily; font.pixelSize: 13
            }
        }
    }

    // ---- bottom bar: session, keyboard layout, power -----------------------
    RowLayout {
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: 24
        spacing: 10

        ComboBox {
            id: sessionBox
            model: sessionModel
            textRole: "name"
            currentIndex: sessionModel.lastIndex
            visible: count > 1
            font.family: root.fontFamily; font.pixelSize: 13
            implicitWidth: 220
        }

        Text {
            visible: keyboard.layouts.length > 1
            text: keyboard.layouts.length > 0 ? keyboard.layouts[keyboard.currentLayout].shortName.toUpperCase() : ""
            color: root.textColor
            font.family: root.fontFamily; font.pixelSize: 13
            MouseArea {
                anchors.fill: parent
                onClicked: keyboard.currentLayout = (keyboard.currentLayout + 1) % keyboard.layouts.length
            }
        }

        Repeater {
            model: [
                { label: qsTr("Sleep"),     can: sddm.canSuspend,  act: "suspend" },
                { label: qsTr("Restart"),   can: sddm.canReboot,   act: "reboot" },
                { label: qsTr("Shut down"), can: sddm.canPowerOff, act: "powerOff" }
            ]
            delegate: Button {
                id: powerButton
                required property var modelData
                visible: modelData.can
                text: modelData.label
                font.family: root.fontFamily; font.pixelSize: 13
                onClicked: {
                    if (modelData.act === "suspend") sddm.suspend();
                    else if (modelData.act === "reboot") sddm.reboot();
                    else sddm.powerOff();
                }
                contentItem: Text {
                    text: powerButton.text; font: powerButton.font; color: root.textColor
                    horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                }
                background: Rectangle {
                    implicitHeight: 34; implicitWidth: 96; radius: 8
                    color: powerButton.hovered ? root.surfaceAlt : root.surface
                    opacity: 0.9
                    border.color: root.border
                }
            }
        }
    }

    Component.onCompleted: password.forceActiveFocus()
}
