pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic

// Ctrl+K: one box for files, folders, playlists, streams and commands.
FocusScope {
    id: jump
    signal chosen(var item, bool queue)
    visible: false
    anchors.fill: parent

    function open() { Finder.query = ""; input.text = ""; Finder.refresh(); visible = true; input.forceActiveFocus() }
    function close() { visible = false }
    function choose(row, queue) {
        const item = Finder.at(row)
        if (!item.kind) return
        close()
        chosen(item, queue)
    }

    MouseArea { anchors.fill: parent; hoverEnabled: true; onClicked: jump.close(); onWheel: e => e.accepted = true }
    Rectangle { anchors.fill: parent; color: Theme.canvas; opacity: 0.7 }
    Rectangle {
        anchors.horizontalCenter: parent.horizontalCenter
        y: Math.round(parent.height * 0.1)
        width: Math.min(680, parent.width - 32)
        height: Math.min(input.height + list.contentHeight + hints.height + 16, parent.height * 0.76)
        radius: 8
        color: Theme.surface
        border.color: Theme.line
        MouseArea { anchors.fill: parent }

        Icon { x: 18; anchors.verticalCenter: input.verticalCenter; name: "search"; size: 20; color: Theme.hover }
        TextField {
            id: input
            anchors { left: parent.left; right: parent.right; leftMargin: 40 }
            height: 58
            focus: true
            background: null
            color: Theme.text
            placeholderText: qsTr("Find a file, folder, playlist or command")
            placeholderTextColor: Theme.muted
            selectionColor: Theme.button
            font.pixelSize: 19
            verticalAlignment: TextInput.AlignVCenter
            onTextChanged: { Finder.query = text; list.currentIndex = 0 }
            Keys.onUpPressed: list.decrementCurrentIndex()
            Keys.onDownPressed: list.incrementCurrentIndex()
            Keys.onEscapePressed: jump.close()
            Keys.onReturnPressed: e => jump.choose(list.currentIndex, (e.modifiers & Qt.ControlModifier) !== 0)
            Keys.onEnterPressed: jump.choose(list.currentIndex, false)
        }
        Rectangle { anchors.bottom: input.bottom; width: parent.width; height: 1; color: Theme.line }
        ListView {
            id: list
            anchors { top: input.bottom; topMargin: 6; left: parent.left; right: parent.right; leftMargin: 8; rightMargin: 8; bottom: hints.top }
            clip: true
            model: Finder
            keyNavigationWraps: true
            highlightMoveDuration: 0
            boundsBehavior: Flickable.StopAtBounds
            delegate: Rectangle {
                id: row
                required property int index
                required property string title
                required property string subtitle
                required property string kind
                width: ListView.view.width
                height: 40
                radius: 4
                color: ListView.isCurrentItem ? Theme.button : mouse.containsMouse ? Theme.raised : "transparent"
                Icon { x: 11; anchors.verticalCenter: parent.verticalCenter; name: row.kind; size: 18; color: row.ListView.isCurrentItem ? Theme.text : Theme.muted }
                TextLine { id: name; x: 42; width: Math.min(implicitWidth, parent.width - x - 100); anchors.verticalCenter: parent.verticalCenter; text: row.title }
                TextLine { anchors { left: name.right; leftMargin: 20; right: parent.right; rightMargin: 12; verticalCenter: parent.verticalCenter } horizontalAlignment: Text.AlignRight; elide: Text.ElideMiddle; text: row.subtitle; color: row.ListView.isCurrentItem ? Theme.text : Theme.muted; font.pixelSize: Theme.small }
                MouseArea { id: mouse; anchors.fill: parent; hoverEnabled: true; onClicked: e => jump.choose(row.index, (e.modifiers & Qt.ControlModifier) !== 0) }
            }
        }
        Item {
            id: hints
            anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
            height: 34
            TextLine { anchors { left: parent.left; leftMargin: 18; verticalCenter: parent.verticalCenter } color: Theme.muted; font.pixelSize: Theme.small; text: Finder.count === 0 ? qsTr("Nothing matches. Try fewer letters, or paste a path or address.") : qsTr("Enter opens, Ctrl+Enter adds to the queue") }
        }
    }
}
