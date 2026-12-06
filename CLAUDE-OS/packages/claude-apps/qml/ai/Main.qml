// CLAUDE AI Settings: the optional Claude assistant. Off by default; the
// "Turn off completely" switch masks the service and blocks its network access.
import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami
import org.kde.kirigamiaddons.formcard as FormCard
import org.claudeos.ui

Kirigami.ApplicationWindow {
    id: root
    title: appTitle
    width: Kirigami.Units.gridUnit * 42
    height: Kirigami.Units.gridUnit * 36
    minimumWidth: Kirigami.Units.gridUnit * 26
    minimumHeight: Kirigami.Units.gridUnit * 22

    Api { id: api; onError: message => root.showPassiveNotification(message, "long") }

    property var st: ({})
    property bool working: false
    property string answer: ""
    function load() { api.call("ai.status", {}, v => st = v, m => st = { installed: false, error: m }) }
    function admin(action, extra) {
        working = true
        api.call("ai.admin", Object.assign({ action: action }, extra || {}),
                 v => { st = v; working = false }, m => { working = false; root.showPassiveNotification(m, "long") })
    }
    Component.onCompleted: load()

    readonly property bool on: st.state === "enabled"

    pageStack.initialPage: FormCard.FormCardPage {
        title: qsTr("Claude AI")

        Kirigami.InlineMessage {
            Layout.fillWidth: true; Layout.margins: Kirigami.Units.largeSpacing
            visible: root.st.installed === false
            type: Kirigami.MessageType.Information
            text: qsTr("The AI component (claude-ai) is not installed. CLAUDE OS works fully without it.")
        }

        FormCard.FormHeader { title: qsTr("Assistant") }
        FormCard.FormCard {
            enabled: root.st.installed !== false && !root.working
            FormCard.FormTextDelegate {
                text: root.st.state === "enabled" ? qsTr("On")
                    : root.st.state === "blocked" ? qsTr("Off and blocked")
                    : qsTr("Off")
                description: root.st.state === "enabled" ? qsTr("Questions you type are sent to Anthropic's API. Nothing is sent in the background.")
                    : root.st.state === "blocked" ? qsTr("The service is masked and its network access is blocked by the firewall.")
                    : qsTr("Nothing is sent anywhere.")
                descriptionItem.wrapMode: Text.Wrap
            }
            FormCard.FormButtonDelegate {
                visible: !root.on
                enabled: root.st.has_key === true
                text: qsTr("Turn on")
                description: root.st.has_key ? "" : qsTr("Add an API key first.")
                icon.name: "media-playback-start"
                onClicked: root.admin("enable")
            }
            FormCard.FormButtonDelegate {
                visible: root.st.state !== "blocked"
                text: qsTr("Turn off completely")
                description: qsTr("Stops and masks the service and blocks its network access. Needs the administrator password.")
                icon.name: "process-stop"
                onClicked: root.admin("disable")
            }
        }

        FormCard.FormHeader { title: qsTr("API key"); visible: root.st.installed !== false }
        FormCard.FormCard {
            visible: root.st.installed !== false
            enabled: !root.working
            FormCard.FormTextDelegate {
                text: root.st.has_key ? qsTr("An API key is stored") : qsTr("No API key stored")
                description: qsTr("Stored only on this computer, readable by the AI service alone (not by apps or other users).")
                descriptionItem.wrapMode: Text.Wrap
            }
            FormCard.FormPasswordFieldDelegate {
                id: keyField
                label: qsTr("Anthropic API key")
                placeholderText: "sk-ant-…"
            }
            FormCard.FormButtonDelegate {
                enabled: keyField.text.length > 20
                text: qsTr("Save key")
                icon.name: "document-save"
                onClicked: { root.admin("set-key", { key: keyField.text }); keyField.text = "" }
            }
            FormCard.FormButtonDelegate {
                visible: root.st.has_key === true
                text: qsTr("Delete key"); icon.name: "edit-delete"
                onClicked: root.admin("delete-key")
            }
        }

        FormCard.FormHeader { title: qsTr("Your consent"); visible: root.on }
        FormCard.FormCard {
            visible: root.on
            FormCard.FormSwitchDelegate {
                text: qsTr("Allow me to send questions to Claude")
                description: qsTr("Per user. Only the text you type in the box below is sent, never your files or screen.")
                checked: root.st.consent === true
                onToggled: api.call("ai.set_consent", { consent: checked }, v => root.st = v)
            }
            FormCard.FormTextDelegate { text: qsTr("Model"); description: root.st.model || "" }
        }

        FormCard.FormHeader { title: qsTr("Ask Claude"); visible: root.on && root.st.consent === true }
        FormCard.FormCard {
            visible: root.on && root.st.consent === true
            FormCard.FormTextAreaDelegate { id: prompt; label: qsTr("Question") }
            FormCard.FormButtonDelegate {
                enabled: prompt.text.trim().length > 0 && api.busy === 0
                text: api.busy > 0 ? qsTr("Waiting for Claude…") : qsTr("Send")
                icon.name: "document-send"
                onClicked: { root.answer = ""; api.call("ai.ask", { prompt: prompt.text }, v => root.answer = v.text) }
            }
            FormCard.FormTextDelegate {
                visible: root.answer.length > 0
                text: root.answer
                textItem.wrapMode: Text.Wrap
                textItem.textFormat: Text.PlainText
            }
        }
    }
}
