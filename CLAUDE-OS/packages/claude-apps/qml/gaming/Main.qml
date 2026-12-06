// Gaming Center: Steam, the performance profile, GameMode, MangoHud,
// Vulkan and controllers at a glance. It never edits game files and does not
// touch anti-cheat; launch options are shown for the user to copy.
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
    height: Kirigami.Units.gridUnit * 38
    minimumWidth: Kirigami.Units.gridUnit * 26
    minimumHeight: Kirigami.Units.gridUnit * 22

    Api { id: api; onError: message => root.showPassiveNotification(message, "long") }

    property var ov: ({})
    property bool loading: true
    function load() { loading = true; api.call("gaming.overview", {}, v => { ov = v; loading = false }, m => { loading = false; root.showPassiveNotification(m, "long") }) }
    Component.onCompleted: load()

    readonly property var steam: ov.steam || ({})
    readonly property var prof: ov.profile || ({})

    pageStack.initialPage: FormCard.FormCardPage {
        title: qsTr("Gaming")
        actions: [ Kirigami.Action { text: qsTr("Refresh"); icon.name: "view-refresh"; onTriggered: root.load() } ]

        QQC2.BusyIndicator { running: root.loading; visible: running; Layout.alignment: Qt.AlignHCenter }

        FormCard.FormHeader { title: qsTr("Steam") }
        FormCard.FormCard {
            FormCard.FormTextDelegate {
                text: !root.steam.installed ? qsTr("Steam is not installed")
                    : root.steam.running ? qsTr("Steam is running")
                    : root.steam.bootstrapped ? qsTr("Steam is ready") : qsTr("Steam is installed; the first start downloads the Steam client (about 500 MB)")
                textItem.wrapMode: Text.Wrap
            }
            FormCard.FormButtonDelegate {
                visible: root.steam.installed === true
                enabled: !root.steam.running
                text: qsTr("Start Steam"); icon.name: "steam"
                onClicked: api.call("gaming.launch_steam", {}, () => root.showPassiveNotification(qsTr("Starting Steam…")))
            }
            FormCard.FormButtonDelegate {
                visible: root.steam.installed === false
                text: qsTr("Get Steam in Discover"); icon.name: "plasmadiscover"
                onClicked: api.call("launch", { app: "org.kde.discover" })
            }
            FormCard.FormTextDelegate {
                text: qsTr("Proton versions")
                description: (root.steam.proton || []).join(", ") || qsTr("None yet. Enable Steam Play in Steam → Settings → Compatibility, Steam then downloads Proton.")
                textItem.wrapMode: Text.Wrap
                descriptionItem.wrapMode: Text.Wrap
            }
        }

        FormCard.FormHeader { title: qsTr("Performance profile") }
        FormCard.FormCard {
            Repeater {
                model: root.prof.profiles || []
                delegate: FormCard.FormRadioDelegate {
                    required property var modelData
                    text: modelData.label
                    checked: root.prof.profile === modelData.id
                    onToggled: if (checked) api.call("profile.apply", { profile: modelData.id }, v => {
                        const o = root.ov; o.profile = v; root.ov = o
                        if ((v.notes || []).length) root.showPassiveNotification(v.notes.join(" "), "long")
                    })
                }
            }
            FormCard.FormTextDelegate {
                text: qsTr("GameMode")
                description: root.ov.gamemode || qsTr("not installed")
            }
        }

        FormCard.FormHeader { title: qsTr("Per-game tools") }
        FormCard.FormCard {
            FormCard.FormSwitchDelegate {
                enabled: root.ov.mangohud === true
                text: qsTr("Performance overlay in every game (MangoHud)")
                description: root.ov.mangohud ? qsTr("Shows FPS, frame time, CPU and GPU load. Applies from the next login.") : qsTr("MangoHud is not installed.")
                checked: root.ov.mangohud_global === true
                onToggled: api.call("gaming.mangohud", { enabled: checked }, v => {
                    const o = root.ov; o.mangohud_global = v.mangohud_global; root.ov = o
                    root.showPassiveNotification(qsTr("Log out and back in to apply."))
                })
            }
            FormCard.FormTextDelegate {
                text: qsTr("Steam launch options for one game")
                description: root.steam.launch_options || ""
                textItem.wrapMode: Text.Wrap
            }
            FormCard.FormButtonDelegate {
                text: qsTr("Copy launch options"); icon.name: "edit-copy"
                onClicked: { clip.text = root.steam.launch_options || ""; clip.selectAll(); clip.copy(); root.showPassiveNotification(qsTr("Copied. Paste into the game's Properties → Launch options in Steam.")) }
            }
            FormCard.FormTextDelegate {
                text: qsTr("Gamescope")
                description: root.ov.gamescope ? qsTr("Installed (add “gamescope -f --” before %command% to use it)") : qsTr("not installed")
            }
        }
        TextEdit { id: clip; visible: false }

        FormCard.FormHeader { title: qsTr("Vulkan") }
        FormCard.FormCard {
            FormCard.FormTextDelegate {
                visible: !root.ov.vulkan || (root.ov.vulkan.devices || []).length === 0
                text: root.ov.vulkan && !root.ov.vulkan.available ? qsTr("vulkaninfo is not installed")
                      : root.ov.vulkan && root.ov.vulkan.error ? qsTr("The graphics driver did not answer in time. Try Refresh.")
                      : qsTr("No Vulkan device found")
            }
            Repeater {
                model: root.ov.vulkan ? root.ov.vulkan.devices : []
                delegate: FormCard.FormTextDelegate {
                    required property var modelData
                    text: modelData.name
                    description: qsTr("Vulkan %1 · %2 %3").arg(modelData.api).arg(modelData.driver).arg(modelData.driver_info)
                }
            }
        }

        FormCard.FormHeader { title: qsTr("Controllers") }
        FormCard.FormCard {
            FormCard.FormTextDelegate {
                visible: (root.ov.controllers || []).length === 0
                text: qsTr("No game controller connected")
                description: qsTr("Xbox, PlayStation and Switch Pro controllers work over USB and Bluetooth.")
            }
            Repeater {
                model: root.ov.controllers || []
                delegate: FormCard.FormTextDelegate {
                    required property var modelData
                    text: modelData.name; icon.name: "input-gaming"
                }
            }
            FormCard.FormButtonDelegate {
                text: qsTr("Bluetooth…"); icon.name: "preferences-system-bluetooth"
                onClicked: api.call("launch", { app: "kcm_bluetooth" })
            }
        }
    }
}
