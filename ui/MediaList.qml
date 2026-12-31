pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic

// Shared list for library, folders and streams. Thumbnails load only for rows on screen.
ListView {
    id: list
    property bool thumbnails: true
    property bool removable: false
    signal play(int row)
    signal removeRow(int row)

    clip: true
    focus: true
    reuseItems: true
    boundsBehavior: Flickable.StopAtBounds
    keyNavigationEnabled: true
    highlightMoveDuration: 0
    currentIndex: 0
    Accessible.role: Accessible.List
    ScrollBar.vertical: ScrollBar {
        id: scroll
        contentItem: Rectangle { implicitWidth: 6; radius: 3; color: scroll.pressed ? Theme.active : Theme.bars; opacity: scroll.size < 1 ? 1 : 0 }
    }

    function pathHere() { return currentItem ? currentItem.path : "" }
    function enqueue(path, placement) { if (path !== "") Player.open([path], placement) }

    Keys.onPressed: e => {
        const page = Math.max(1, Math.floor(height / 52) - 1)
        if (e.key === Qt.Key_Return || e.key === Qt.Key_Enter) {
            if (e.modifiers & Qt.ShiftModifier) enqueue(pathHere(), Player.Next)
            else if (currentIndex >= 0 && count > 0) play(currentIndex)
        }
        else if (e.key === Qt.Key_A && !e.modifiers) enqueue(pathHere(), Player.Append)
        else if (e.key === Qt.Key_Delete && removable) removeRow(currentIndex)
        else if (e.key === Qt.Key_Home) currentIndex = 0
        else if (e.key === Qt.Key_End) currentIndex = count - 1
        else if (e.key === Qt.Key_PageDown) currentIndex = Math.min(count - 1, currentIndex + page)
        else if (e.key === Qt.Key_PageUp) currentIndex = Math.max(0, currentIndex - page)
        else return
        e.accepted = true
    }

    delegate: Rectangle {
        id: row
        required property int index
        required property string path
        required property string title
        required property string subtitle
        required property string kind
        required property string duration
        readonly property bool current: ListView.isCurrentItem
        readonly property bool playing: path !== "" && path === Player.path
        width: ListView.view.width
        height: 52
        radius: 4
        color: current ? Theme.raised : mouse.containsMouse ? Theme.surface : "transparent"
        border.width: current && list.activeFocus ? 1 : 0
        border.color: Theme.active
        Accessible.role: Accessible.ListItem
        Accessible.name: title

        MouseArea {
            id: mouse
            anchors.fill: parent
            hoverEnabled: true
            acceptedButtons: Qt.LeftButton | Qt.MiddleButton
            onPressed: { list.currentIndex = row.index; list.forceActiveFocus() }
            onClicked: e => { if (e.button === Qt.MiddleButton) list.enqueue(row.path, Player.Append) }
            onDoubleClicked: e => { if (e.button === Qt.LeftButton) list.play(row.index) }
        }
        Item {
            id: art
            x: 10
            width: 64
            height: 36
            anchors.verticalCenter: parent.verticalCenter
            Image {
                id: thumb
                anchors.fill: parent
                asynchronous: true
                fillMode: row.kind === "audio" ? Image.PreserveAspectFit : Image.PreserveAspectCrop
                sourceSize: Qt.size(128, 128)
                source: list.thumbnails && (row.kind === "audio" || row.kind === "video") ? "image://thumb/" + encodeURIComponent(row.path) : ""
            }
            Icon { visible: thumb.status !== Image.Ready || thumb.implicitWidth < 2; anchors.centerIn: parent; name: row.kind; size: 22; color: row.kind === "folder" ? Theme.hover : Theme.muted }
        }
        Column {
            anchors { left: art.right; leftMargin: 14; right: actions.visible ? actions.left : time.left; rightMargin: 12; verticalCenter: parent.verticalCenter }
            TextLine { width: parent.width; text: row.title; color: row.playing ? Theme.hover : Theme.text; font.weight: row.playing ? Font.DemiBold : Font.Medium }
            TextLine { width: parent.width; visible: text !== ""; text: row.subtitle; color: Theme.muted; font.pixelSize: Theme.small }
        }
        Row {
            id: actions
            anchors { right: time.left; rightMargin: 4; verticalCenter: parent.verticalCenter }
            visible: rowHover.hovered || (row.current && list.activeFocus)
            IconButton { text: qsTr("Play next"); hint: "Shift+Enter"; glyph: "after"; glyphSize: 18; focusPolicy: Qt.NoFocus; onClicked: list.enqueue(row.path, Player.Next) }
            IconButton { text: qsTr("Add to queue"); hint: "A"; glyph: "plus"; glyphSize: 18; focusPolicy: Qt.NoFocus; onClicked: list.enqueue(row.path, Player.Append) }
            IconButton { visible: list.removable; text: qsTr("Remove"); hint: "Delete"; glyph: "close"; glyphSize: 18; focusPolicy: Qt.NoFocus; onClicked: list.removeRow(row.index) }
        }
        HoverHandler { id: rowHover }
        TextLine { id: time; anchors { right: parent.right; rightMargin: 16; verticalCenter: parent.verticalCenter } width: Math.max(implicitWidth, 36); horizontalAlignment: Text.AlignRight; text: row.duration; color: Theme.muted; font.pixelSize: Theme.small; font.features: ({ "tnum": 1 }) }
    }
}
