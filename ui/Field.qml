import QtQuick
import QtQuick.Controls.Basic

TextField {
    id: field
    color: Theme.text
    placeholderTextColor: Theme.muted
    selectionColor: Theme.button
    selectedTextColor: Theme.text
    font.pixelSize: Theme.body
    leftPadding: 12
    rightPadding: 12
    implicitHeight: 36
    verticalAlignment: TextInput.AlignVCenter
    background: Rectangle {
        radius: 4
        color: Theme.surface
        border.width: field.activeFocus ? 2 : 1
        border.color: field.activeFocus ? Theme.hover : Theme.line
    }
}
