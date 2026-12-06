// Welcome to CLAUDE OS: a short first-login tour. Every step is optional and
// only opens the real settings; nothing is changed without a click.
import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami
import org.claudeos.ui

Kirigami.ApplicationWindow {
    id: root
    title: appTitle
    width: Kirigami.Units.gridUnit * 40
    height: Kirigami.Units.gridUnit * 30
    minimumWidth: Kirigami.Units.gridUnit * 28
    minimumHeight: Kirigami.Units.gridUnit * 24

    Api { id: api; onError: message => root.showPassiveNotification(message, "long") }

    property var st: ({})
    property var theme: ({})
    property var drv: ({})
    property var ai: ({})
    property var region: ({})
    property bool relogin: false
    property int step: 0

    Component.onCompleted: {
        api.call("welcome.state", {}, v => st = v)
        api.call("appearance.state", {}, v => theme = v)
        api.call("drivers.status", {}, v => drv = v)
        api.call("ai.status", {}, v => ai = v, () => ai = { installed: false })
        api.call("region.state", {}, v => region = v)
    }

    readonly property var steps: [
        { title: qsTr("Welcome to CLAUDE OS"), icon: "claude-os" },
        { title: qsTr("Choose your look"), icon: "preferences-desktop-theme-global" },
        { title: qsTr("Graphics and gaming"), icon: "input-gaming" },
        { title: qsTr("Updates and privacy"), icon: "security-high" },
        { title: qsTr("You're all set"), icon: "dialog-ok-apply" }
    ]

    function finish() { api.call("welcome.done", {}, () => Qt.quit()) }
    // One click: language, formats and keyboard layouts that belong together.
    function chooseLanguage(lang) {
        const czech = lang === "cs_CZ"
        api.call("region.keyboard", { layouts: czech ? ["cz", "us"] : ["us"], switch: "grp:alt_shift_toggle" }, () => {})
        api.call("region.language", { language: lang, formats: czech ? "cs_CZ" : "en_US" }, v => {
            region = v; relogin = v.relogin_needed === true
        })
    }

    pageStack.globalToolBar.style: Kirigami.ApplicationHeaderStyle.None
    pageStack.initialPage: Kirigami.Page {
        padding: Kirigami.Units.gridUnit * 2
        footer: QQC2.ToolBar {
            contentItem: RowLayout {
                QQC2.Button { text: qsTr("Skip"); flat: true; visible: root.step < root.steps.length - 1; onClicked: root.finish() }
                Item { Layout.fillWidth: true }
                Repeater {
                    model: root.steps.length
                    delegate: Rectangle {
                        required property int index
                        width: Kirigami.Units.smallSpacing * 2; height: width; radius: width / 2
                        color: index === root.step ? Kirigami.Theme.highlightColor : Kirigami.Theme.disabledTextColor
                    }
                }
                Item { Layout.fillWidth: true }
                QQC2.Button { text: qsTr("Back"); enabled: root.step > 0; onClicked: root.step-- }
                QQC2.Button {
                    highlighted: true
                    text: root.step === root.steps.length - 1 ? qsTr("Start using CLAUDE OS") : qsTr("Next")
                    onClicked: root.step === root.steps.length - 1 ? root.finish() : root.step++
                }
            }
        }

        ColumnLayout {
            anchors.fill: parent
            spacing: Kirigami.Units.largeSpacing
            Kirigami.Icon {
                source: root.steps[root.step].icon
                Layout.alignment: Qt.AlignHCenter
                implicitWidth: Kirigami.Units.iconSizes.huge; implicitHeight: implicitWidth
            }
            Kirigami.Heading { text: root.steps[root.step].title; level: 1; Layout.alignment: Qt.AlignHCenter }

            StackLayout {
                currentIndex: root.step
                Layout.fillWidth: true
                Layout.fillHeight: true

                // 0: intro
                ColumnLayout {
                    QQC2.Label {
                        Layout.fillWidth: true; wrapMode: Text.Wrap; horizontalAlignment: Text.AlignHCenter
                        text: qsTr("A fast, clean desktop for work and games. This short tour shows the few things worth setting up. You can open it again any time from the application menu.")
                    }
                    RowLayout {
                        Layout.alignment: Qt.AlignHCenter
                        Layout.topMargin: Kirigami.Units.largeSpacing
                        spacing: Kirigami.Units.largeSpacing
                        Kirigami.Icon { source: "preferences-desktop-locale"; implicitWidth: Kirigami.Units.iconSizes.smallMedium; implicitHeight: implicitWidth }
                        // Language names are shown in their own language on purpose.
                        QQC2.Button {
                            text: "English"; checkable: true; autoExclusive: true
                            checked: root.region.language === "en_US"
                            onClicked: root.chooseLanguage("en_US")
                        }
                        QQC2.Button {
                            text: "Čeština"; checkable: true; autoExclusive: true
                            checked: root.region.language === "cs_CZ"
                            onClicked: root.chooseLanguage("cs_CZ")
                        }
                    }
                    Kirigami.InlineMessage {
                        Layout.fillWidth: true
                        visible: root.relogin
                        type: Kirigami.MessageType.Information
                        text: qsTr("The new language is used after you log out and back in.")
                        actions: Kirigami.Action {
                            text: qsTr("Log out now"); icon.name: "system-log-out"
                            onTriggered: api.call("session.logout", {})
                        }
                    }
                    Kirigami.InlineMessage {
                        Layout.fillWidth: true
                        visible: root.st.live === true
                        type: Kirigami.MessageType.Information
                        text: qsTr("You are trying CLAUDE OS from the USB stick. Nothing is saved after a restart.")
                    }
                    QQC2.Button {
                        Layout.alignment: Qt.AlignHCenter
                        visible: root.st.live === true
                        highlighted: true
                        text: qsTr("Install CLAUDE OS…")
                        icon.name: "system-software-install"
                        onClicked: api.call("launch", { app: "claude-installer" })
                    }
                }
                // 1: theme
                ColumnLayout {
                    QQC2.Label {
                        Layout.fillWidth: true; wrapMode: Text.Wrap; horizontalAlignment: Text.AlignHCenter
                        text: qsTr("Dark is the default. You can change this later in Settings.")
                    }
                    RowLayout {
                        Layout.alignment: Qt.AlignHCenter
                        spacing: Kirigami.Units.largeSpacing
                        Repeater {
                            model: [{ id: "dark", name: qsTr("Dark") }, { id: "light", name: qsTr("Light") }, { id: "auto", name: qsTr("Automatic") }]
                            delegate: QQC2.Button {
                                required property var modelData
                                text: modelData.name
                                checkable: true
                                checked: root.theme.theme === modelData.id
                                onClicked: api.call("appearance.theme", { mode: modelData.id }, v => root.theme = v)
                            }
                        }
                    }
                }
                // 2: graphics and gaming
                ColumnLayout {
                    QQC2.Label {
                        Layout.fillWidth: true; wrapMode: Text.Wrap; horizontalAlignment: Text.AlignHCenter
                        text: root.drv.state === "open-driver" ? qsTr("An NVIDIA graphics card was found. For the best gaming performance install the NVIDIA driver (needs the internet and a restart).")
                            : root.drv.state === "nvidia-active" ? qsTr("The NVIDIA driver is installed and active.")
                            : root.drv.state === "reboot-needed" ? qsTr("The NVIDIA driver is installed. Restart to use it.")
                            : qsTr("Your graphics work with the built-in open-source drivers. No setup needed.")
                    }
                    QQC2.Button {
                        Layout.alignment: Qt.AlignHCenter
                        visible: root.drv.state === "open-driver"
                        text: qsTr("Open graphics driver settings")
                        onClicked: api.call("launch", { app: "org.claudeos.settings" })
                    }
                    QQC2.Button {
                        Layout.alignment: Qt.AlignHCenter
                        text: qsTr("Open Gaming Center")
                        icon.name: "input-gaming"
                        onClicked: api.call("launch", { app: "org.claudeos.gaming" })
                    }
                }
                // 3: updates and privacy
                ColumnLayout {
                    QQC2.Label {
                        Layout.fillWidth: true; wrapMode: Text.Wrap; horizontalAlignment: Text.AlignHCenter
                        text: qsTr("Security updates install automatically. CLAUDE OS collects no telemetry.")
                    }
                    QQC2.Label {
                        Layout.fillWidth: true; wrapMode: Text.Wrap; horizontalAlignment: Text.AlignHCenter
                        visible: root.ai.installed !== false
                        text: qsTr("The Claude AI assistant is optional and off until you turn it on in AI Settings.")
                    }
                    RowLayout {
                        Layout.alignment: Qt.AlignHCenter
                        QQC2.Button { text: qsTr("Check for updates"); icon.name: "system-software-update"; onClicked: api.call("launch", { app: "org.claudeos.updates" }) }
                        QQC2.Button { visible: root.ai.installed !== false; text: qsTr("AI Settings"); onClicked: api.call("launch", { app: "org.claudeos.ai" }) }
                    }
                }
                // 4: done
                ColumnLayout {
                    QQC2.Label {
                        Layout.fillWidth: true; wrapMode: Text.Wrap; horizontalAlignment: Text.AlignHCenter
                        text: qsTr("Find apps in Discover, change anything in Settings, and read the user guide for tips.")
                    }
                    RowLayout {
                        Layout.alignment: Qt.AlignHCenter
                        QQC2.Button { text: qsTr("Discover"); icon.name: "plasmadiscover"; onClicked: api.call("launch", { app: "org.kde.discover" }) }
                        QQC2.Button { text: qsTr("User guide"); icon.name: "help-contents"; onClicked: api.call("open_url", { url: "file:///usr/share/doc/claude-os/user-guide.html" }) }
                    }
                }
            }
        }
    }
}
