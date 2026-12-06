// CLAUDE Update Manager: system packages (PackageKit), Flatpak apps and
// firmware (fwupd). Installing needs the administrator password (polkit).
import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami
import org.kde.kirigamiaddons.formcard as FormCard
import org.claudeos.ui

Kirigami.ApplicationWindow {
    id: root
    title: appTitle
    width: Kirigami.Units.gridUnit * 44
    height: Kirigami.Units.gridUnit * 36
    minimumWidth: Kirigami.Units.gridUnit * 26
    minimumHeight: Kirigami.Units.gridUnit * 22

    Api { id: api; onError: message => root.showPassiveNotification(message, "long") }

    property var ov: ({})
    property bool working: false
    property int pct: -1
    property string statusText: ""
    property string errorText: ""
    readonly property var pkgs: ov.system ? ov.system.packages : []
    readonly property var apps: ov.flatpak ? ov.flatpak.apps : []
    readonly property var firmware: ov.firmware ? ov.firmware.devices : []

    function progress(p, text) { pct = p; if (text) statusText = text }
    function check() {
        working = true; errorText = ""; statusText = qsTr("Checking for updates…"); pct = -1
        api.call("updates.overview", {}, v => {
            ov = v; working = false; statusText = ""
            api.call("updates.firmware", {}, f => { const o = ov; o.firmware = f; ov = o })
        }, m => { working = false; errorText = m }, progress)
    }
    function installAll() {
        working = true; errorText = ""; statusText = qsTr("Installing updates…"); pct = -1
        const next = () => {
            if (apps.length > 0) {
                statusText = qsTr("Updating apps…")
                api.call("updates.flatpak_update", {}, () => check(), m => { working = false; errorText = m }, progress)
            } else check()
        }
        if (pkgs.length > 0)
            api.call("updates.install", { ids: pkgs.map(p => p.id) }, next, m => { working = false; errorText = m }, progress)
        else next()
    }
    Component.onCompleted: check()

    pageStack.initialPage: FormCard.FormCardPage {
        title: qsTr("Updates")
        actions: [
            Kirigami.Action { text: qsTr("Check again"); icon.name: "view-refresh"; enabled: !root.working; onTriggered: root.check() }
        ]

        Kirigami.InlineMessage {
            Layout.fillWidth: true; Layout.margins: Kirigami.Units.largeSpacing
            visible: root.errorText.length > 0; type: Kirigami.MessageType.Error; text: root.errorText
        }
        Kirigami.InlineMessage {
            Layout.fillWidth: true; Layout.margins: Kirigami.Units.largeSpacing
            visible: !!(root.ov.reboot && root.ov.reboot.required)
            type: Kirigami.MessageType.Warning
            text: qsTr("Restart the computer to finish installing updates.")
        }

        FormCard.FormCard {
            Layout.topMargin: Kirigami.Units.largeSpacing
            FormCard.AbstractFormDelegate {
                background: null
                contentItem: ColumnLayout {
                    Kirigami.Heading {
                        level: 2
                        Layout.fillWidth: true
                        wrapMode: Text.Wrap
                        text: root.working ? root.statusText
                            : root.pkgs.length + root.apps.length === 0 ? qsTr("Your system is up to date")
                            : qsTr("%n update(s) available", "", root.pkgs.length + root.apps.length)
                    }
                    QQC2.Label {
                        visible: !root.working && !!root.ov.release
                        text: root.ov.release || ""; opacity: 0.7
                    }
                    QQC2.ProgressBar {
                        visible: root.working; Layout.fillWidth: true
                        indeterminate: root.pct < 0 || root.pct > 100; from: 0; to: 100; value: root.pct
                    }
                }
            }
            FormCard.FormButtonDelegate {
                visible: !root.working && root.pkgs.length + root.apps.length > 0
                text: qsTr("Install all updates")
                description: root.ov.system && root.ov.system.security > 0 ? qsTr("Includes %n security update(s)", "", root.ov.system.security) : ""
                icon.name: "system-software-update"
                onClicked: root.installAll()
            }
        }

        FormCard.FormHeader { title: qsTr("System (%1)").arg(root.pkgs.length); visible: root.pkgs.length > 0 }
        FormCard.FormCard {
            visible: root.pkgs.length > 0
            Repeater {
                model: root.pkgs.slice(0, 200)
                delegate: FormCard.FormTextDelegate {
                    required property var modelData
                    text: modelData.name + " " + modelData.version
                    description: (modelData.kind === "security" ? qsTr("Security update · ") : "") + (modelData.summary || "")
                    icon.name: modelData.kind === "security" ? "security-high" : "package-x-generic"
                }
            }
        }
        FormCard.FormHeader { title: qsTr("Apps (%1)").arg(root.apps.length); visible: root.apps.length > 0 }
        FormCard.FormCard {
            visible: root.apps.length > 0
            Repeater {
                model: root.apps
                delegate: FormCard.FormTextDelegate {
                    required property var modelData
                    text: modelData.id; description: modelData.version + " · " + modelData.origin
                }
            }
        }
        FormCard.FormHeader { title: qsTr("Firmware"); visible: root.firmware.length > 0 }
        FormCard.FormCard {
            visible: root.firmware.length > 0
            Repeater {
                model: root.firmware
                delegate: FormCard.FormTextDelegate {
                    required property var modelData
                    text: modelData.name || ""
                    description: qsTr("%1 → %2 (install from Discover or with fwupdmgr update)").arg(modelData.current || "?").arg(modelData.new || "?")
                }
            }
        }
        FormCard.FormHeader { title: qsTr("Automatic updates") }
        FormCard.FormCard {
            FormCard.FormTextDelegate {
                text: qsTr("Security updates")
                description: root.ov.auto ? (root.ov.auto.security_updates_automatic ? qsTr("Installed automatically every day") : qsTr("Not installed automatically")) : ""
            }
        }
    }
}
