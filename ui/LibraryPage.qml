pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic

FocusScope {
    id: page
    signal addFolder()

    Row {
        id: tabs
        x: 24
        y: 18
        spacing: 22
        Repeater {
            model: [{ kind: "audio", name: qsTr("Music") }, { kind: "video", name: qsTr("Videos") }, { kind: "playlist", name: qsTr("Playlists") }]
            AbstractButton {
                id: tab
                required property var modelData
                readonly property bool current: Library.kind === modelData.kind
                height: 36
                focusPolicy: Qt.TabFocus
                Accessible.name: modelData.name
                Keys.onReturnPressed: click()
                onClicked: { Library.kind = modelData.kind; list.currentIndex = 0; list.forceActiveFocus() }
                contentItem: TextLine { text: tab.modelData.name; font.pixelSize: Theme.heading; font.weight: Font.DemiBold; color: tab.current || tab.hovered ? Theme.text : Theme.muted; verticalAlignment: Text.AlignVCenter }
                background: Item {
                    Rectangle { visible: tab.current || tab.visualFocus; anchors { left: parent.left; right: parent.right; bottom: parent.bottom } height: 3; color: tab.visualFocus ? Theme.hover : Theme.active }
                }
            }
        }
    }
    Row {
        anchors { right: parent.right; rightMargin: 24; top: parent.top; topMargin: 18 }
        spacing: 8
        BusyIndicator { visible: Library.scanning; width: 36; height: 36; palette.dark: Theme.active; Accessible.name: qsTr("Scanning folders") }
        Field {
            id: filter
            width: Math.max(120, Math.min(220, page.width - tabs.width - 260))
            placeholderText: qsTr("Filter")
            onTextChanged: Library.filter = text
            Keys.onDownPressed: list.forceActiveFocus()
            Keys.onReturnPressed: if (list.count > 0) list.play(0)
            Keys.onEscapePressed: { text = ""; list.forceActiveFocus() }
        }
        TextButton { text: qsTr("Play all"); primary: true; enabled: list.count > 0; onClicked: Player.open(Library.paths()) }
    }

    MediaList {
        id: list
        anchors { top: tabs.bottom; topMargin: 14; left: parent.left; right: parent.right; bottom: roots.top; leftMargin: 14; rightMargin: 14 }
        model: Library
        onPlay: row => Library.kind === "playlist" ? Player.open([Library.pathAt(row)]) : Player.open(Library.paths(), Player.Replace, Library.pathAt(row))
    }
    Column {
        anchors.centerIn: list
        visible: list.count === 0 && !Library.scanning
        spacing: 16
        width: Math.min(420, parent.width - 48)
        TextLine {
            width: parent.width
            wrapMode: Text.Wrap
            horizontalAlignment: Text.AlignHCenter
            color: Theme.muted
            font.pixelSize: 16
            text: filter.text !== "" ? qsTr("Nothing matches “%1”.").arg(filter.text)
                : Library.kind === "playlist" ? qsTr("Save a queue as a playlist and it shows up here.")
                : Library.kind === "audio" ? qsTr("No music in your library folders yet. Add the folder where you keep it.")
                                           : qsTr("No videos in your library folders yet. Add the folder where you keep them.")
        }
        TextButton { visible: filter.text === "" && Library.kind !== "playlist"; anchors.horizontalCenter: parent.horizontalCenter; text: qsTr("Add folder"); primary: true; onClicked: page.addFolder() }
    }

    Flow {
        id: roots
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom; margins: 14; leftMargin: 24; rightMargin: 24 }
        spacing: 8
        TextLine { height: 28; verticalAlignment: Text.AlignVCenter; text: qsTr("Folders in library"); color: Theme.muted; font.pixelSize: Theme.small }
        Repeater {
            model: Library.roots
            Rectangle {
                id: chip
                required property string modelData
                width: name.implicitWidth + 40
                height: 28
                radius: 4
                color: Theme.surface
                TextLine { id: name; x: 10; anchors.verticalCenter: parent.verticalCenter; text: chip.modelData; font.pixelSize: Theme.small }
                IconButton { anchors.right: parent.right; width: 28; height: 28; glyph: "close"; glyphSize: 14; text: qsTr("Remove from library"); onClicked: Library.removeRoot(chip.modelData) }
            }
        }
        TextButton { height: 28; text: qsTr("Add folder"); font.pixelSize: Theme.small; onClicked: page.addFolder() }
    }
    onActiveFocusChanged: if (activeFocus && !filter.activeFocus) list.forceActiveFocus()
}
