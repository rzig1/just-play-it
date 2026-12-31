pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic

// The command rail: where you are, and one key to be somewhere else.
Rectangle {
    id: rail
    required property string page
    required property bool inspecting
    signal go(string page)
    signal inspect()
    signal find()
    signal help()
    width: 76
    color: Theme.surface

    component Stop: AbstractButton {
        id: stop
        property string glyph
        property string keys
        property bool current: false
        width: rail.width
        height: 56
        focusPolicy: Qt.TabFocus
        Accessible.name: text
        Keys.onReturnPressed: click()
        ToolTip.visible: hovered && keys !== ""
        ToolTip.delay: 600
        ToolTip.text: keys
        background: Item {
            Rectangle {
                anchors { fill: parent; margins: 4 }
                radius: 4
                color: stop.hovered && !stop.current ? Theme.raised : "transparent"
                border.width: stop.visualFocus ? 2 : 0
                border.color: Theme.hover
            }
            // The logo's play triangle points at the page you are on.
            Icon {
                visible: stop.current
                x: -2
                anchors.verticalCenter: parent.verticalCenter
                name: "marker"
                size: 14
                color: Theme.active
            }
        }
        contentItem: Column {
            topPadding: 8
            spacing: 3
            Icon {
                anchors.horizontalCenter: parent.horizontalCenter
                name: stop.glyph
                size: 20
                color: stop.current ? Theme.hover : stop.hovered ? Theme.text : Theme.muted
            }
            TextLine {
                anchors.horizontalCenter: parent.horizontalCenter
                text: stop.text
                font.pixelSize: Theme.small
                font.weight: stop.current ? Font.DemiBold : Font.Normal
                color: stop.current || stop.hovered ? Theme.text : Theme.muted
            }
        }
    }

    Image {
        id: mark
        anchors.horizontalCenter: parent.horizontalCenter
        y: 14
        width: 40
        height: 40
        sourceSize: Qt.size(80, 80)
        source: "assets/just-play-it.svg"
    }
    Column {
        anchors { top: mark.bottom; topMargin: 14 }
        Stop { text: qsTr("Playing"); glyph: "now"; keys: "Ctrl+1"; current: rail.page === "now" && !rail.inspecting; onClicked: rail.go("now") }
        Stop { text: qsTr("Library"); glyph: "library"; keys: "Ctrl+2"; current: rail.page === "library"; onClicked: rail.go("library") }
        Stop { text: qsTr("Folders"); glyph: "folder"; keys: "Ctrl+3"; current: rail.page === "folders"; onClicked: rail.go("folders") }
        Stop { text: qsTr("Queue"); glyph: "queue"; keys: "Ctrl+4"; current: rail.page === "queue"; onClicked: rail.go("queue") }
        Stop { text: qsTr("Streams"); glyph: "stream"; keys: "Ctrl+5"; current: rail.page === "streams"; onClicked: rail.go("streams") }
        Stop { text: qsTr("Inspector"); glyph: "inspector"; keys: "Ctrl+6"; current: rail.page === "now" && rail.inspecting; onClicked: rail.inspect() }
    }
    Row {
        anchors { bottom: parent.bottom; bottomMargin: 10; horizontalCenter: parent.horizontalCenter }
        IconButton { width: 32; text: qsTr("Find anything"); hint: "Ctrl+K"; glyph: "search"; glyphSize: 18; onClicked: rail.find() }
        IconButton { width: 32; text: qsTr("Keyboard shortcuts"); hint: "?"; glyph: "help"; glyphSize: 18; onClicked: rail.help() }
    }
}
