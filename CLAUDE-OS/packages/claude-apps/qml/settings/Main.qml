// Settings: the CLAUDE OS specific settings in one place; the rest is
// linked to the matching System Settings module.
import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami
import org.kde.kirigamiaddons.formcard as FormCard
import org.claudeos.ui

Kirigami.ApplicationWindow {
    id: root
    title: appTitle
    width: Kirigami.Units.gridUnit * 56
    height: Kirigami.Units.gridUnit * 38
    minimumWidth: Kirigami.Units.gridUnit * 30
    minimumHeight: Kirigami.Units.gridUnit * 24

    Api { id: api; onError: message => root.showPassiveNotification(message, "long") }

    readonly property var pages: [
        { id: "appearance", name: qsTr("Appearance"), icon: "preferences-desktop-theme-global", comp: appearancePage },
        { id: "display", name: qsTr("Displays"), icon: "preferences-desktop-display", comp: displayPage },
        { id: "region", name: qsTr("Language & region"), icon: "preferences-desktop-locale", comp: regionPage },
        { id: "keyboard", name: qsTr("Keyboard"), icon: "preferences-desktop-keyboard", comp: keyboardPage },
        { id: "performance", name: qsTr("Performance"), icon: "speedometer", comp: performancePage },
        { id: "drivers", name: qsTr("Graphics drivers"), icon: "video-display", comp: driversPage },
        { id: "updates", name: qsTr("Updates"), icon: "system-software-update", comp: updatesPage },
        { id: "privacy", name: qsTr("Privacy & AI"), icon: "preferences-system-privacy", comp: privacyPage },
        { id: "about", name: qsTr("About this PC"), icon: "help-about", comp: aboutPage }
    ]
    property string currentPage: ""

    function openPage(pid) {
        const p = pages.find(x => x.id === pid) || pages[0]
        currentPage = p.id
        // Created here, under the page row, so it is part of the scene from the start.
        const page = p.comp.createObject(pageStack)
        const old = pageStack.depth > 0 ? pageStack.items[0] : null
        if (old) { pageStack.replace(page); old.destroy() }
        else pageStack.push(page)
    }

    globalDrawer: Kirigami.GlobalDrawer {
        modal: false
        collapsible: false
        width: Kirigami.Units.gridUnit * 13
        header: Kirigami.AbstractApplicationHeader {
            contentItem: RowLayout {
                anchors.fill: parent
                anchors.leftMargin: Kirigami.Units.largeSpacing
                Kirigami.Icon { source: "claude-os"; implicitWidth: Kirigami.Units.iconSizes.medium; implicitHeight: implicitWidth }
                Kirigami.Heading { level: 3; text: qsTr("Settings"); Layout.fillWidth: true }
            }
        }
        actions: root.pages.map(p => pageAction.createObject(root, { pid: p.id, text: p.name, iconName: p.icon }))
    }
    Component {
        id: pageAction
        Kirigami.Action {
            property string pid
            property string iconName
            icon.name: iconName
            checkable: true
            checked: root.currentPage === pid
            onTriggered: root.openPage(pid)
        }
    }

    Component.onCompleted: Qt.callLater(openPage, backend.initialPage())

    // ---------------------------------------------------------------- Appearance
    Component {
        id: appearancePage
        FormCard.FormCardPage {
            title: qsTr("Appearance")
            property var st: ({})
            function refresh() { api.call("appearance.state", {}, v => st = v) }
            Component.onCompleted: refresh()

            FormCard.FormHeader { title: qsTr("Theme") }
            FormCard.FormCard {
                FormCard.FormRadioDelegate {
                    text: qsTr("CLAUDE Dark"); description: qsTr("Navy and graphite, the default")
                    checked: st.theme === "dark"
                    onToggled: if (checked) api.call("appearance.theme", { mode: "dark" }, v => st = v)
                }
                FormCard.FormRadioDelegate {
                    text: qsTr("CLAUDE Light")
                    checked: st.theme === "light"
                    onToggled: if (checked) api.call("appearance.theme", { mode: "light" }, v => st = v)
                }
                FormCard.FormRadioDelegate {
                    text: qsTr("Automatic"); description: qsTr("Light by day, dark at night")
                    checked: st.theme === "auto"
                    onToggled: if (checked) api.call("appearance.theme", { mode: "auto" }, v => st = v)
                }
            }
            FormCard.FormHeader { title: qsTr("Effects") }
            FormCard.FormCard {
                FormCard.FormSwitchDelegate {
                    text: qsTr("Animations")
                    description: qsTr("Short transitions. Turn off for an instant, static desktop.")
                    checked: st.animations === true
                    onToggled: api.call("appearance.animations", { enabled: checked }, v => st = v)
                }
                FormCard.FormSwitchDelegate {
                    text: qsTr("Transparency and blur")
                    description: qsTr("Translucent panel and menus. Off makes everything opaque.")
                    checked: st.transparency === true
                    onToggled: api.call("appearance.transparency", { enabled: checked }, v => st = v)
                }
            }
            FormCard.FormCard {
                Layout.topMargin: Kirigami.Units.largeSpacing
                FormCard.FormButtonDelegate {
                    text: qsTr("Wallpaper, colours, icons and fonts…")
                    icon.name: "preferences-desktop-wallpaper"
                    onClicked: api.call("launch", { app: "kcm_lookandfeel" })
                }
            }
        }
    }

    // ---------------------------------------------------------------- Displays
    Component {
        id: displayPage
        FormCard.FormCardPage {
            id: dpage
            title: qsTr("Displays")
            property var outputs: []
            property string error: ""
            function load() {
                api.call("display.outputs", {}, v => { outputs = v.outputs; error = "" }, m => error = m)
            }
            function apply(call, args) {
                api.call(call, args, v => outputs = v.outputs, m => root.showPassiveNotification(m, "long"))
            }
            Component.onCompleted: load()

            Kirigami.InlineMessage {
                Layout.fillWidth: true; Layout.margins: Kirigami.Units.largeSpacing
                visible: dpage.error.length > 0; type: Kirigami.MessageType.Error; text: dpage.error
            }
            Repeater {
                model: dpage.outputs
                delegate: ColumnLayout {
                    id: out
                    required property var modelData
                    readonly property var sizes: {
                        const seen = {}, list = []
                        for (const m of modelData.modes) {
                            const k = m.width + "×" + m.height
                            if (!seen[k]) { seen[k] = true; list.push(k) }
                        }
                        return list
                    }
                    readonly property string curSize: modelData.current ? modelData.current.width + "×" + modelData.current.height : ""
                    readonly property var rates: modelData.modes.filter(m => (m.width + "×" + m.height) === curSize)
                    spacing: 0
                    Layout.fillWidth: true
                    FormCard.FormHeader {
                        title: modelData.name + (modelData.max_refresh ? qsTr(" — up to %1 Hz").arg(Math.round(modelData.max_refresh)) : "")
                    }
                    FormCard.FormCard {
                        FormCard.FormComboBoxDelegate {
                            text: qsTr("Resolution")
                            model: out.sizes
                            currentIndex: out.sizes.indexOf(out.curSize)
                            onActivated: idx => {
                                const sz = out.sizes[idx]
                                const best = modelData.modes.filter(m => (m.width + "×" + m.height) === sz)
                                                            .sort((a, b) => b.refresh - a.refresh)[0]
                                dpage.apply("display.mode", { output: modelData.name, mode: best.id })
                            }
                        }
                        FormCard.FormComboBoxDelegate {
                            text: qsTr("Refresh rate")
                            model: out.rates.map(m => m.refresh.toFixed(m.refresh % 1 ? 2 : 0) + " Hz")
                            currentIndex: out.rates.findIndex(m => modelData.current && m.id === modelData.current.id)
                            onActivated: idx => dpage.apply("display.mode", { output: modelData.name, mode: out.rates[idx].id })
                        }
                        FormCard.FormComboBoxDelegate {
                            readonly property var scales: [1, 1.25, 1.5, 1.75, 2, 2.5, 3]
                            text: qsTr("Scale")
                            model: scales.map(s => Math.round(s * 100) + " %")
                            currentIndex: scales.indexOf(modelData.scale)
                            onActivated: idx => dpage.apply("display.scale", { output: modelData.name, scale: scales[idx] })
                        }
                        FormCard.FormComboBoxDelegate {
                            readonly property var policies: ["never", "automatic", "always"]
                            text: qsTr("Variable refresh rate (VRR / FreeSync / G-SYNC Compatible)")
                            description: modelData.vrr_capable === false ? qsTr("This display or driver does not report VRR support.") : ""
                            enabled: modelData.vrr_capable !== false
                            model: [qsTr("Off"), qsTr("Automatic (full-screen games)"), qsTr("Always")]
                            currentIndex: policies.indexOf(modelData.vrr_policy)
                            onActivated: idx => dpage.apply("display.vrr", { output: modelData.name, policy: policies[idx] })
                        }
                    }
                }
            }
            FormCard.FormCard {
                Layout.topMargin: Kirigami.Units.largeSpacing
                FormCard.FormTextDelegate {
                    text: qsTr("CLAUDE OS does not limit the frame rate or refresh rate. Arrangement, HDR and orientation are in System Settings.")
                    textItem.wrapMode: Text.Wrap
                }
                FormCard.FormButtonDelegate {
                    text: qsTr("Arrangement and more…"); icon.name: "preferences-desktop-display"
                    onClicked: api.call("launch", { app: "kcm_kscreen" })
                }
            }
        }
    }

    // ---------------------------------------------------------------- Performance
    Component {
        id: performancePage
        FormCard.FormCardPage {
            id: ppage
            title: qsTr("Performance")
            property var cur: ({})
            property var notes: []
            Component.onCompleted: api.call("profile.current", {}, v => cur = v)
            readonly property var descriptions: ({
                "balanced": qsTr("Everyday use: responsive and efficient."),
                "performance": qsTr("Maximum CPU performance. Uses more power."),
                "gaming": qsTr("Performance plus GameMode held active, background file indexing paused."),
                "power-saving": qsTr("Longest battery life and quietest fans. Indexing paused.")
            })
            FormCard.FormHeader { title: qsTr("Performance profile") }
            FormCard.FormCard {
                Repeater {
                    model: ppage.cur.profiles || []
                    delegate: FormCard.FormRadioDelegate {
                        required property var modelData
                        text: modelData.label
                        description: ppage.descriptions[modelData.id] || ""
                        checked: ppage.cur.profile === modelData.id
                        onToggled: if (checked) api.call("profile.apply", { profile: modelData.id },
                                                         v => { ppage.cur = v; ppage.notes = v.notes || [] })
                    }
                }
            }
            Kirigami.InlineMessage {
                Layout.fillWidth: true; Layout.margins: Kirigami.Units.largeSpacing
                visible: ppage.notes.length > 0; type: Kirigami.MessageType.Warning
                text: ppage.notes.join("\n")
            }
            FormCard.FormHeader { title: qsTr("Current state") }
            FormCard.FormCard {
                FormCard.FormTextDelegate { text: qsTr("Power profile"); description: ppage.cur.ppd || qsTr("not available") }
                FormCard.FormTextDelegate {
                    text: qsTr("Power profiles offered by this PC")
                    description: (ppage.cur.ppd_available || []).join(", ") || qsTr("none")
                }
                FormCard.FormTextDelegate { text: qsTr("GameMode"); description: ppage.cur.gamemode || "" }
            }
        }
    }

    // ---------------------------------------------------------------- Drivers
    Component {
        id: driversPage
        FormCard.FormCardPage {
            id: drv
            title: qsTr("Graphics drivers")
            property var st: ({})
            property bool working: false
            property string progressText: ""
            function load() { working = true; api.call("drivers.status", {}, v => { st = v; working = false }, m => { working = false; root.showPassiveNotification(m, "long") }) }
            Component.onCompleted: load()
            readonly property var stateText: ({
                "no-nvidia": qsTr("No NVIDIA graphics card found. The open-source drivers (Mesa) are in use and need no setup."),
                "open-driver": qsTr("An NVIDIA card is present but uses the open-source driver. Install the NVIDIA driver for full gaming performance, CUDA and NVENC."),
                "reboot-needed": qsTr("The NVIDIA driver is installed. Restart to start using it."),
                "nvidia-active": qsTr("The NVIDIA driver is installed and active.")
            })
            QQC2.BusyIndicator { running: drv.working; visible: running; Layout.alignment: Qt.AlignHCenter }
            Kirigami.InlineMessage {
                Layout.fillWidth: true; Layout.margins: Kirigami.Units.largeSpacing
                visible: !!drv.st.state
                type: drv.st.state === "open-driver" ? Kirigami.MessageType.Information
                    : drv.st.state === "reboot-needed" ? Kirigami.MessageType.Warning : Kirigami.MessageType.Positive
                text: drv.stateText[drv.st.state] || ""
            }
            FormCard.FormHeader { title: qsTr("Graphics hardware") }
            FormCard.FormCard {
                Repeater {
                    model: drv.st.gpus || []
                    delegate: FormCard.FormTextDelegate {
                        required property var modelData
                        text: modelData.name || modelData.vendor
                        description: qsTr("Driver in use: %1").arg(modelData.driver || qsTr("none"))
                    }
                }
                FormCard.FormTextDelegate {
                    text: qsTr("Secure Boot"); description: drv.st.secure_boot || ""
                }
                FormCard.FormTextDelegate {
                    visible: !!(drv.st.nvidia_smi && drv.st.nvidia_smi.driver_version)
                    text: qsTr("NVIDIA driver version")
                    description: drv.st.nvidia_smi ? (drv.st.nvidia_smi.driver_version || "") : ""
                }
            }
            FormCard.FormHeader { title: qsTr("NVIDIA driver"); visible: drv.st.nvidia_present === true }
            FormCard.FormCard {
                visible: drv.st.nvidia_present === true
                FormCard.FormButtonDelegate {
                    enabled: !drv.working && !!drv.st.recommended
                    text: qsTr("Install recommended driver (%1)").arg(drv.st.recommended || "–")
                    description: qsTr("Ubuntu's signed driver: works with Secure Boot and follows kernel updates.")
                    icon.name: "download"
                    onClicked: {
                        drv.working = true
                        api.call("drivers.install", {}, v => { drv.st = v; drv.working = false },
                                 m => { drv.working = false; root.showPassiveNotification(m, "long") })
                    }
                }
                FormCard.FormButtonDelegate {
                    enabled: !drv.working && (drv.st.installed || []).length > 0
                    text: qsTr("Remove NVIDIA driver (recovery)")
                    description: qsTr("Return to the open-source driver if the screen stays black or games crash.")
                    icon.name: "edit-undo"
                    onClicked: {
                        drv.working = true
                        api.call("drivers.recover", {}, v => { drv.st = v; drv.working = false },
                                 m => { drv.working = false; root.showPassiveNotification(m, "long") })
                    }
                }
            }
            FormCard.FormCard {
                Layout.topMargin: Kirigami.Units.largeSpacing
                FormCard.FormTextDelegate {
                    text: qsTr("If the desktop does not start after a driver change, choose “Safe graphics” in the boot menu (hold Shift or press Esc while starting) and remove the driver here.")
                    textItem.wrapMode: Text.Wrap
                }
            }
        }
    }

    // ---------------------------------------------------------------- Updates
    Component {
        id: updatesPage
        FormCard.FormCardPage {
            title: qsTr("Updates")
            FormCard.FormHeader { title: qsTr("Software updates") }
            FormCard.FormCard {
                FormCard.FormTextDelegate {
                    text: qsTr("Security updates are installed automatically every day. Feature updates of the system and apps are offered in Update Manager.")
                    textItem.wrapMode: Text.Wrap
                }
                FormCard.FormButtonDelegate {
                    text: qsTr("Open Update Manager"); icon.name: "system-software-update"
                    onClicked: api.call("launch", { app: "org.claudeos.updates" })
                }
                FormCard.FormButtonDelegate {
                    text: qsTr("Get apps (Discover)"); icon.name: "plasmadiscover"
                    onClicked: api.call("launch", { app: "org.kde.discover" })
                }
            }
        }
    }

    // ---------------------------------------------------------------- Language & region
    Component {
        id: regionPage
        FormCard.FormCardPage {
            id: rpage
            title: qsTr("Language & region")
            property var st: ({})
            property var zones: []
            property bool relogin: false
            readonly property var langIds: Object.keys(st.languages || {})
            readonly property var fmtIds: Object.keys(st.formats_choices || {})
            function update(v) { st = v; if (v.relogin_needed !== undefined) relogin = relogin || v.relogin_needed }
            Component.onCompleted: {
                api.call("region.state", {}, v => st = v)
                api.call("region.timezones", {}, v => zones = v.timezones)
            }

            Kirigami.InlineMessage {
                Layout.fillWidth: true; Layout.margins: Kirigami.Units.largeSpacing
                visible: rpage.relogin || (!!rpage.st.language && rpage.st.language !== rpage.st.running_language)
                type: Kirigami.MessageType.Information
                text: qsTr("The new language is used after you log out and back in.")
                actions: Kirigami.Action {
                    text: qsTr("Log out now"); icon.name: "system-log-out"
                    onTriggered: api.call("session.logout", {})
                }
            }
            Kirigami.InlineMessage {
                Layout.fillWidth: true; Layout.margins: Kirigami.Units.largeSpacing
                visible: (rpage.st.missing_locales || []).length > 0
                type: Kirigami.MessageType.Warning
                text: qsTr("Not installed on this system: %1").arg((rpage.st.missing_locales || []).join(", "))
            }

            FormCard.FormHeader { title: qsTr("Language") }
            FormCard.FormCard {
                Choice {
                    text: qsTr("Desktop language")
                    description: qsTr("Menus, apps and messages. Text that is not translated stays in English.")
                    keys: rpage.langIds
                    labels: rpage.langIds.map(k => rpage.st.languages[k])
                    value: rpage.st.language || ""
                    onChosen: key => api.call("region.language", { language: key }, v => rpage.update(v))
                }
                Choice {
                    text: qsTr("Formats")
                    description: qsTr("Date, time, numbers, currency and units")
                    keys: rpage.fmtIds
                    labels: rpage.fmtIds.map(k => rpage.st.formats_choices[k])
                    value: rpage.st.formats || ""
                    onChosen: key => api.call("region.formats", { formats: key }, v => rpage.update(v))
                }
                FormCard.FormButtonDelegate {
                    text: qsTr("Use for the login screen and new users")
                    description: rpage.st.system_language === rpage.st.language ? qsTr("Already the same")
                                 : qsTr("Asks for an administrator password")
                    enabled: rpage.st.system_language !== rpage.st.language
                    icon.name: "system-users"
                    onClicked: api.call("region.system_language", { language: rpage.st.language }, v => rpage.st = v)
                }
            }

            FormCard.FormHeader { title: qsTr("Time zone") }
            FormCard.FormCard {
                Choice {
                    text: qsTr("Time zone")
                    description: qsTr("The clock is set automatically from the internet.")
                    keys: rpage.zones
                    labels: rpage.zones.map(z => z.replace(/_/g, " "))
                    value: rpage.st.timezone || ""
                    onChosen: key => api.call("region.timezone", { timezone: key }, v => rpage.st = v)
                }
            }
            FormCard.FormCard {
                Layout.topMargin: Kirigami.Units.largeSpacing
                FormCard.FormButtonDelegate {
                    text: qsTr("More languages and detailed formats…")
                    icon.name: "preferences-desktop-locale"
                    onClicked: api.call("launch", { app: "kcm_regionandlang" })
                }
            }
        }
    }

    // ---------------------------------------------------------------- Keyboard
    Component {
        id: keyboardPage
        FormCard.FormCardPage {
            id: kpage
            title: qsTr("Keyboard")
            property var kb: ({ layouts: [], choices: {}, switch_choices: {} })
            readonly property var allIds: Object.keys(kb.choices || {})
            readonly property var addable: allIds.filter(k => kb.layouts.indexOf(k) < 0)
            readonly property var switchIds: Object.keys(kb.switch_choices || {})
            function set(layouts, sw) {
                api.call("region.keyboard", { layouts: layouts, switch: sw === undefined ? kb.switch : sw },
                         v => kb = v.keyboard)
            }
            Component.onCompleted: api.call("region.state", {}, v => kb = v.keyboard)

            FormCard.FormHeader { title: qsTr("Layouts") }
            FormCard.FormCard {
                Repeater {
                    model: kpage.kb.layouts
                    delegate: FormCard.AbstractFormDelegate {
                        required property string modelData
                        required property int index
                        background: null
                        contentItem: RowLayout {
                            Kirigami.Icon { source: "input-keyboard"; implicitWidth: Kirigami.Units.iconSizes.smallMedium; implicitHeight: implicitWidth }
                            QQC2.Label {
                                Layout.fillWidth: true
                                text: (kpage.kb.choices[modelData] || modelData)
                                      + (index === 0 ? "  ·  " + qsTr("default") : "")
                            }
                            QQC2.ToolButton {
                                icon.name: "go-up"; visible: index > 0
                                QQC2.ToolTip.text: qsTr("Make default"); QQC2.ToolTip.visible: hovered
                                onClicked: {
                                    const l = kpage.kb.layouts.slice(); l.splice(index, 1); l.unshift(modelData); kpage.set(l)
                                }
                            }
                            QQC2.ToolButton {
                                icon.name: "list-remove"; enabled: kpage.kb.layouts.length > 1
                                QQC2.ToolTip.text: qsTr("Remove"); QQC2.ToolTip.visible: hovered
                                onClicked: kpage.set(kpage.kb.layouts.filter(x => x !== modelData))
                            }
                        }
                    }
                }
                FormCard.FormComboBoxDelegate {
                    text: qsTr("Add a layout")
                    enabled: kpage.kb.layouts.length < 4 && kpage.addable.length > 0
                    displayText: qsTr("Choose…")
                    model: kpage.addable.map(k => kpage.kb.choices[k])
                    currentIndex: -1
                    onActivated: idx => kpage.set(kpage.kb.layouts.concat([kpage.addable[idx]]))
                }
            }
            FormCard.FormHeader { title: qsTr("Switching") }
            FormCard.FormCard {
                Choice {
                    text: qsTr("Switch layouts with")
                    description: qsTr("The current layout is shown in the system tray; click it to switch.")
                    enabled: kpage.kb.layouts.length > 1
                    keys: kpage.switchIds
                    labels: kpage.switchIds.map(k => kpage.kb.switch_choices[k])
                    value: kpage.kb.switch || ""
                    onChosen: key => kpage.set(kpage.kb.layouts, key)
                }
            }
            FormCard.FormCard {
                Layout.topMargin: Kirigami.Units.largeSpacing
                FormCard.FormButtonDelegate {
                    text: qsTr("Key repeat, Num Lock and more keyboard settings…")
                    icon.name: "preferences-desktop-keyboard"
                    onClicked: api.call("launch", { app: "kcm_keyboard" })
                }
            }
        }
    }

    // ---------------------------------------------------------------- Privacy
    Component {
        id: privacyPage
        FormCard.FormCardPage {
            id: priv
            title: qsTr("Privacy & AI")
            property var ai: ({})
            Component.onCompleted: api.call("ai.status", {}, v => ai = v, m => ai = { installed: false })
            FormCard.FormHeader { title: qsTr("Privacy") }
            FormCard.FormCard {
                FormCard.FormTextDelegate {
                    text: qsTr("CLAUDE OS collects no telemetry. Crash reporting and usage statistics are not installed.")
                    textItem.wrapMode: Text.Wrap
                }
                FormCard.FormButtonDelegate {
                    text: qsTr("Firewall…"); icon.name: "security-high"
                    onClicked: api.call("launch", { app: "kcm_firewall" })
                }
            }
            FormCard.FormHeader { title: qsTr("Claude AI (optional)") }
            FormCard.FormCard {
                FormCard.FormTextDelegate {
                    text: priv.ai.installed === false ? qsTr("The AI component is not installed.")
                        : priv.ai.state === "blocked" ? qsTr("Turned off and blocked: the service cannot start or reach the network.")
                        : priv.ai.state === "enabled" ? qsTr("Turned on. Nothing is sent unless you ask Claude something.")
                        : qsTr("Turned off. Nothing is sent anywhere.")
                    textItem.wrapMode: Text.Wrap
                }
                FormCard.FormButtonDelegate {
                    visible: priv.ai.installed !== false
                    text: qsTr("Open AI Settings"); icon.name: "claude-os"
                    onClicked: api.call("launch", { app: "org.claudeos.ai" })
                }
            }
        }
    }

    // ---------------------------------------------------------------- About
    Component {
        id: aboutPage
        FormCard.FormCardPage {
            id: about
            title: qsTr("About this PC")
            property var s: ({})
            property var size: ({})
            Component.onCompleted: {
                api.call("sys.summary", {}, v => s = v)
                api.call("sys.size", {}, v => size = v)
            }
            FormCard.FormHeader { title: qsTr("System") }
            FormCard.FormCard {
                FormCard.FormTextDelegate { text: qsTr("Operating system"); description: about.s.os ? about.s.os.name : "" }
                FormCard.FormTextDelegate { text: qsTr("Kernel"); description: about.s.os ? about.s.os.kernel : "" }
                FormCard.FormTextDelegate { text: qsTr("Computer name"); description: about.s.hostname || "" }
                FormCard.FormTextDelegate {
                    text: qsTr("Firmware")
                    description: (about.s.firmware || "") + (about.s.secure_boot ? qsTr(", Secure Boot %1").arg(about.s.secure_boot) : "")
                }
            }
            FormCard.FormHeader { title: qsTr("Hardware") }
            FormCard.FormCard {
                FormCard.FormTextDelegate {
                    text: qsTr("Processor")
                    description: about.s.cpu ? qsTr("%1 (%2 cores, %3 threads)").arg(about.s.cpu.model).arg(about.s.cpu.cores).arg(about.s.cpu.threads) : ""
                }
                FormCard.FormTextDelegate { text: qsTr("Memory"); description: about.s.memory ? Fmt.bytes(about.s.memory.total) : "" }
                Repeater {
                    model: about.s.gpus || []
                    delegate: FormCard.FormTextDelegate {
                        required property var modelData
                        text: qsTr("Graphics"); description: modelData.name || modelData.vendor
                    }
                }
                FormCard.FormTextDelegate {
                    text: qsTr("Disk")
                    description: about.s.disk ? qsTr("%1 free of %2").arg(Fmt.bytes(about.s.disk.free)).arg(Fmt.bytes(about.s.disk.total)) : ""
                }
            }
            FormCard.FormHeader { title: qsTr("Space used by CLAUDE OS"); visible: !!about.size.system_without_swap_bytes }
            FormCard.FormCard {
                visible: !!about.size.system_without_swap_bytes
                FormCard.FormTextDelegate { text: qsTr("System (without swap)"); description: Fmt.bytes(about.size.system_without_swap_bytes) }
                FormCard.FormTextDelegate { text: qsTr("Installed packages"); description: String(about.size.packages || "") }
            }
        }
    }
}
