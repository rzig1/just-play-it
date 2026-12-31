import QtQuick
import QtQuick.Controls.Basic

// Behind the video. Music gets its title set large; an empty player gets a way to start.
Item {
    id: page
    readonly property int art: Math.round(Math.min(height * 0.62, width * 0.36, 420))
    readonly property int artX: Math.round(Math.max(32, width * 0.07))
    signal openFiles()
    signal openFolder()

    Rectangle { anchors.fill: parent; color: "black"; visible: Player.active && Player.hasVideo }

    Item {
        anchors.fill: parent
        visible: Player.active && !Player.hasVideo
        Image {
            visible: !Player.hasCover
            x: page.artX
            anchors.verticalCenter: parent.verticalCenter
            width: page.art
            height: page.art
            sourceSize: Qt.size(840, 840)
            source: "assets/just-play-it.svg"
        }
        Column {
            anchors { left: parent.left; leftMargin: page.artX * 2 + page.art; right: parent.right; rightMargin: 40; verticalCenter: parent.verticalCenter }
            spacing: 6
            TextLine {
                width: parent.width
                text: Player.title
                wrapMode: Text.Wrap
                maximumLineCount: 3
                font.pixelSize: page.width > 760 ? Theme.display : 28
                font.weight: Font.DemiBold
                lineHeight: 1.05
            }
            TextLine { width: parent.width; visible: text !== ""; text: Player.artist; font.pixelSize: Theme.heading }
            TextLine { width: parent.width; visible: text !== ""; text: Player.album; font.pixelSize: 16; color: Theme.muted }
        }
    }

    Column {
        visible: !Player.active
        anchors.centerIn: parent
        spacing: 20
        width: Math.min(parent.width - 48, 460)
        Image { anchors.horizontalCenter: parent.horizontalCenter; width: 148; height: 148; sourceSize: Qt.size(296, 296); source: "assets/just-play-it.svg" }
        TextLine {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            text: qsTr("Drop files or folders here, or press Ctrl+K to find something.")
            font.pixelSize: 18
        }
        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 10
            TextButton { text: qsTr("Open files"); primary: true; onClicked: page.openFiles() }
            TextButton { text: qsTr("Open folder"); onClicked: page.openFolder() }
            TextButton { visible: Player.hasLastQueue(); text: qsTr("Resume last queue"); onClicked: Player.resumeLastQueue() }
        }
    }
}
