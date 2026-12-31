pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic

FocusScope {
    id: page
    readonly property bool inLibrary: Library.roots.includes(Browser.folder)

    IconButton { id: up; x: 16; y: 18; text: qsTr("Up one folder"); hint: "Backspace"; glyph: "up"; onClicked: Browser.up() }
    ListView { // breadcrumb
        id: crumbs
        anchors { left: up.right; leftMargin: 6; right: tools.left; rightMargin: 12; top: parent.top; topMargin: 18 }
        height: 36
        orientation: ListView.Horizontal
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        model: Browser.crumbs
        onCountChanged: Qt.callLater(positionViewAtEnd)
        delegate: Row {
            id: crumb
            required property var modelData
            required property int index
            readonly property bool last: index === crumbs.count - 1
            height: 36
            Icon { visible: crumb.index > 0; anchors.verticalCenter: parent.verticalCenter; name: "marker"; size: 9; color: Theme.bars }
            AbstractButton {
                id: hop
                height: 36
                leftPadding: 8
                rightPadding: 8
                focusPolicy: Qt.TabFocus
                Accessible.name: crumb.modelData.name
                Keys.onReturnPressed: click()
                onClicked: Browser.folder = crumb.modelData.path
                background: Rectangle { radius: 4; color: hop.hovered && !crumb.last ? Theme.raised : "transparent"; border.width: hop.visualFocus ? 2 : 0; border.color: Theme.hover }
                contentItem: TextLine { text: crumb.modelData.name; verticalAlignment: Text.AlignVCenter; font.pixelSize: crumb.last ? Theme.heading : 16; font.weight: crumb.last ? Font.DemiBold : Font.Normal; color: crumb.last || hop.hovered ? Theme.text : Theme.muted }
            }
        }
    }
    Row {
        id: tools
        anchors { right: parent.right; rightMargin: 24; top: parent.top; topMargin: 18 }
        spacing: 8
        TextButton { visible: page.width > 620; text: page.inLibrary ? qsTr("Remove from library") : qsTr("Add to library"); onClicked: page.inLibrary ? Library.removeRoot(Browser.folder) : Library.addRoot(Browser.folder) }
        TextButton { text: qsTr("Play folder"); primary: true; enabled: list.count > 0; onClicked: Player.open([Browser.folder]) }
    }
    MediaList {
        id: list
        anchors { top: crumbs.bottom; topMargin: 14; left: parent.left; right: parent.right; bottom: parent.bottom; margins: 14 }
        model: Browser
        onPlay: row => Browser.activate(row)
        Keys.onBackPressed: Browser.up()
        Keys.priority: Keys.BeforeItem
        Keys.onPressed: e => { if (e.key === Qt.Key_Backspace) { Browser.up(); e.accepted = true } }
        Connections {
            target: Browser
            function onLoadingChanged() { if (!Browser.loading) { list.currentIndex = Browser.landing; list.positionViewAtIndex(Browser.landing, ListView.Contain) } }
        }
    }
    TextLine { anchors.centerIn: list; visible: list.count === 0 && !Browser.loading; text: qsTr("No folders or media files here."); color: Theme.muted; font.pixelSize: 16 }
    onActiveFocusChanged: if (activeFocus) list.forceActiveFocus()
}
