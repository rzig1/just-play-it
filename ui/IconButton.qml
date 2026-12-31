import QtQuick
import QtQuick.Controls.Basic

AbstractButton {
    id: button
    property string glyph
    property string hint: ""      // shortcut shown in the tooltip
    property int glyphSize: 20
    property bool on: false
    implicitWidth: 36
    implicitHeight: 36
    focusPolicy: Qt.TabFocus
    opacity: enabled ? 1 : 0.35
    Accessible.name: text
    Keys.onReturnPressed: click()

    ToolTip.visible: hovered && text !== ""
    ToolTip.delay: 600
    ToolTip.text: hint === "" ? text : text + "  (" + hint + ")"

    background: Rectangle {
        radius: 4
        color: button.down ? Theme.line : button.hovered ? Theme.raised : "transparent"
        border.width: button.visualFocus ? 2 : 0
        border.color: Theme.hover
    }
    contentItem: Item {
        Icon {
            anchors.centerIn: parent
            name: button.glyph
            size: button.glyphSize
            color: button.on ? Theme.hover : button.hovered ? Theme.text : Theme.muted
        }
    }
}
