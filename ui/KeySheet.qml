pragma ComponentBehavior: Bound
import QtQuick

FocusScope {
    id: sheet
    property var commands: []
    visible: false
    anchors.fill: parent
    function open() { visible = true; forceActiveFocus() }
    function close() { visible = false }
    Keys.onPressed: e => { close(); e.accepted = true }

    Rectangle { anchors.fill: parent; color: Theme.canvas; opacity: 0.94 }
    MouseArea { anchors.fill: parent; hoverEnabled: true; onClicked: sheet.close() }
    Column {
        anchors.centerIn: parent
        spacing: 20
        TextLine { text: qsTr("Keyboard shortcuts"); font.pixelSize: Theme.heading; font.weight: Font.DemiBold }
        Flow {
            flow: Flow.TopToBottom
            height: Math.min(sheet.height - 120, 480)
            spacing: 0
            Repeater {
                model: sheet.commands.filter(c => c.keys).concat([
                    { keys: "Enter", name: qsTr("Play the selected row") }, { keys: "Shift+Enter", name: qsTr("Play it next") },
                    { keys: "A", name: qsTr("Add it to the queue") }, { keys: "Alt+↑ ↓", name: qsTr("Move a queue row") },
                    { keys: "Backspace", name: qsTr("Up one folder") }])
                Item {
                    id: line
                    required property var modelData
                    width: 290
                    height: 28
                    TextLine { width: 84; text: line.modelData.keys; font.weight: Font.DemiBold; color: Theme.hover }
                    TextLine { x: 92; width: parent.width - x - 10; text: line.modelData.name }
                }
            }
        }
    }
}
