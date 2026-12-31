import QtQuick

// Controls laid over the small window; they appear with the pointer.
Item {
    id: mini
    signal restore()
    signal dragWindow()
    readonly property bool awake: hover.hovered || !Player.hasVideo || !Player.playing
    HoverHandler { id: hover }
    MouseArea {
        anchors.fill: parent
        onPressed: mini.dragWindow()
        onDoubleClicked: mini.restore()
    }
    Rectangle {
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
        height: 84
        color: Qt.alpha(Theme.canvas, Player.hasVideo ? 0.88 : 1)
        opacity: mini.awake ? 1 : 0
        visible: opacity > 0
        Behavior on opacity { NumberAnimation { duration: Theme.fast } }
        TextLine { anchors { left: parent.left; leftMargin: 14 + (Player.hasCover ? 76 : 0); right: buttons.left; rightMargin: 8; top: parent.top; topMargin: 16 } text: Player.active ? Player.title : qsTr("Nothing playing"); font.weight: Font.Medium }
        Row {
            id: buttons
            anchors { right: parent.right; rightMargin: 8; top: parent.top; topMargin: 6 }
            IconButton { text: qsTr("Previous"); glyph: "previous"; onClicked: Player.previous() }
            IconButton { text: Player.playing ? qsTr("Pause") : qsTr("Play"); glyph: Player.playing ? "pause" : "play"; on: true; onClicked: Player.toggle() }
            IconButton { text: qsTr("Next"); glyph: "next"; onClicked: Player.next() }
            IconButton { text: qsTr("Back to full view"); hint: "Esc"; glyph: "full"; onClicked: mini.restore() }
        }
        SeekBar { anchors { left: parent.left; leftMargin: 14 + (Player.hasCover ? 76 : 0); right: parent.right; rightMargin: 14; bottom: parent.bottom; bottomMargin: 8 } height: 26 }
    }
}
