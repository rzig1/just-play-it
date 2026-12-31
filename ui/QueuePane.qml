pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic

// Used twice: as the split pane beside any page, and full width as the Queue page.
FocusScope {
    id: pane
    property bool naming: false
    function focusList() { list.currentIndex = Math.max(0, Player.queue.current); list.forceActiveFocus() }

    TextLine { id: title; x: 20; y: 18; height: 36; verticalAlignment: Text.AlignVCenter; text: qsTr("Queue"); font.pixelSize: Theme.heading; font.weight: Font.DemiBold; visible: !pane.naming }
    TextLine { anchors { left: title.right; leftMargin: 10; baseline: title.baseline } visible: !pane.naming && Player.queue.count > 0; text: Player.queue.current < 0 ? String(Player.queue.count) : qsTr("%1 of %2").arg(Player.queue.current + 1).arg(Player.queue.count); color: Theme.muted }
    Field {
        id: playlistName
        visible: pane.naming
        anchors { left: parent.left; leftMargin: 16; right: tools.left; rightMargin: 8; top: parent.top; topMargin: 18 }
        placeholderText: qsTr("Playlist name")
        Keys.onReturnPressed: if (Player.saveQueue(text)) { pane.naming = false; text = ""; pane.focusList() }
        Keys.onEscapePressed: { pane.naming = false; pane.focusList() }
    }
    Row {
        id: tools
        anchors { right: parent.right; rightMargin: 12; top: parent.top; topMargin: 18 }
        IconButton { text: pane.naming ? qsTr("Cancel") : qsTr("Save as playlist"); glyph: pane.naming ? "close" : "save"; enabled: Player.queue.count > 0; onClicked: { pane.naming = !pane.naming; if (pane.naming) playlistName.forceActiveFocus() } }
        TextButton { text: qsTr("Clear"); enabled: Player.queue.count > 0; onClicked: Player.clearQueue() }
    }

    ListView {
        id: list
        property int dragFrom: -1
        property int dropAt: -1
        anchors { top: title.bottom; topMargin: 14; left: parent.left; right: parent.right; bottom: parent.bottom; margins: 10 }
        clip: true
        focus: true
        reuseItems: true
        model: Player.queue
        boundsBehavior: Flickable.StopAtBounds
        highlightMoveDuration: 0
        interactive: dragFrom < 0
        Accessible.role: Accessible.List
        ScrollBar.vertical: ScrollBar { id: scroll; contentItem: Rectangle { implicitWidth: 6; radius: 3; color: scroll.pressed ? Theme.active : Theme.bars; opacity: scroll.size < 1 ? 1 : 0 } }
        Keys.onPressed: e => {
            const alt = e.modifiers & Qt.AltModifier
            if (e.key === Qt.Key_Return || e.key === Qt.Key_Enter) Player.playIndex(currentIndex)
            else if (e.key === Qt.Key_Delete && count > 0) Player.removeIndex(currentIndex)
            else if (alt && e.key === Qt.Key_Up && currentIndex > 0) { Player.moveIndex(currentIndex, currentIndex - 1); follow(currentIndex - 1) }
            else if (alt && e.key === Qt.Key_Down && currentIndex < count - 1) { Player.moveIndex(currentIndex, currentIndex + 1); follow(currentIndex + 1) }
            else return
            e.accepted = true
        }
        property int wanted: -1
        function follow(row) { wanted = row }
        Connections {
            target: Player.queue
            function onChanged() { if (list.wanted >= 0) { list.currentIndex = Math.min(list.wanted, list.count - 1); list.wanted = -1 } }
        }

        delegate: Rectangle {
            id: row
            required property int index
            required property string title
            required property string subtitle
            required property string duration
            required property bool isCurrent
            readonly property bool selected: ListView.isCurrentItem
            width: ListView.view.width
            height: 48
            radius: 4
            opacity: list.dragFrom === index ? 0.4 : 1
            color: selected && list.activeFocus ? Theme.raised : hover.hovered ? Theme.raised : "transparent"
            border.width: selected && list.activeFocus ? 1 : 0
            border.color: Theme.active
            Accessible.role: Accessible.ListItem
            Accessible.name: title
            HoverHandler { id: hover }
            MouseArea {
                anchors.fill: parent
                onPressed: { list.currentIndex = row.index; list.forceActiveFocus() }
                onDoubleClicked: Player.playIndex(row.index)
            }
            Item {
                x: 6
                width: 24
                height: parent.height
                Icon { anchors.centerIn: parent; visible: row.isCurrent && !hover.hovered; name: "marker"; size: 14; color: Theme.hover }
                Icon { anchors.centerIn: parent; visible: hover.hovered; name: "grip"; size: 18; color: Theme.muted }
                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.SizeVerCursor
                    preventStealing: true
                    onPressed: list.dragFrom = list.dropAt = row.index
                    onPositionChanged: e => {
                        const y = mapToItem(list.contentItem, 0, e.y).y
                        list.dropAt = Math.max(0, Math.min(list.count - 1, Math.floor(y / row.height)))
                    }
                    onReleased: { Player.moveIndex(list.dragFrom, list.dropAt); list.follow(list.dropAt); list.dragFrom = list.dropAt = -1 }
                    onCanceled: list.dragFrom = list.dropAt = -1
                }
            }
            Column {
                anchors { left: parent.left; leftMargin: 38; right: time.left; rightMargin: 10; verticalCenter: parent.verticalCenter }
                TextLine { width: parent.width; text: row.title; color: row.isCurrent ? Theme.hover : Theme.text; font.weight: row.isCurrent ? Font.DemiBold : Font.Normal }
                TextLine { width: parent.width; text: row.subtitle; color: Theme.muted; font.pixelSize: Theme.small }
            }
            TextLine { id: time; visible: !hover.hovered; anchors { right: parent.right; rightMargin: 12; verticalCenter: parent.verticalCenter } text: row.duration; color: Theme.muted; font.pixelSize: Theme.small; font.features: ({ "tnum": 1 }) }
            IconButton { visible: hover.hovered; anchors { right: parent.right; rightMargin: 4; verticalCenter: parent.verticalCenter } focusPolicy: Qt.NoFocus; text: qsTr("Remove"); hint: "Delete"; glyph: "close"; glyphSize: 16; onClicked: Player.removeIndex(row.index) }
            Rectangle { // drop position
                visible: list.dropAt === row.index && list.dragFrom !== row.index
                width: parent.width
                height: 2
                y: list.dropAt > list.dragFrom ? parent.height - 2 : 0
                color: Theme.hover
            }
        }
    }
    TextLine { anchors.centerIn: list; width: parent.width - 48; visible: Player.queue.count === 0; wrapMode: Text.Wrap; horizontalAlignment: Text.AlignHCenter; text: qsTr("The queue is empty. Press A on any file to add it."); color: Theme.muted }
    onActiveFocusChanged: if (activeFocus && !playlistName.activeFocus) list.forceActiveFocus()
}
