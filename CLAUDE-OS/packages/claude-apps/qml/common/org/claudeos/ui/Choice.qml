// A combo box row that selects one of `keys` (shown as `labels`) and follows
// `value` from the backend. The index is set after the model has been
// replaced, because replacing a combo box model resets its index.
import QtQuick
import org.kde.kirigamiaddons.formcard as FormCard

FormCard.FormComboBoxDelegate {
    id: choice
    property var keys: []
    property var labels: keys
    property string value: ""
    signal chosen(string key)

    model: labels
    function sync() { currentIndex = keys.indexOf(value) }
    onValueChanged: Qt.callLater(sync)
    onLabelsChanged: Qt.callLater(sync)
    onKeysChanged: Qt.callLater(sync)
    Component.onCompleted: Qt.callLater(sync)
    onActivated: idx => { if (idx >= 0 && idx < keys.length && keys[idx] !== value) chosen(keys[idx]) }
}
