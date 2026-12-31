import QtQuick
import QtQuick.Controls.Basic

AbstractButton {
    id: button
    property bool primary: false
    implicitHeight: 36
    leftPadding: 16
    rightPadding: 16
    focusPolicy: Qt.TabFocus
    opacity: enabled ? 1 : 0.4
    Keys.onReturnPressed: click()
    background: Rectangle {
        radius: 4
        color: button.primary ? (button.hovered ? Theme.active : Theme.button) : button.hovered ? Theme.line : Theme.raised
        border.width: button.visualFocus ? 2 : 0
        border.color: button.primary ? Theme.text : Theme.hover
    }
    contentItem: Text {
        text: button.text
        color: Theme.text
        font.pixelSize: Theme.body
        font.weight: Font.Medium
        verticalAlignment: Text.AlignVCenter
        horizontalAlignment: Text.AlignHCenter
    }
}
