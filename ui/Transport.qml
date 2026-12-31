import QtQuick
import QtQuick.Controls.Basic

Rectangle {
    id: bar
    property bool tall: false            // the waveform gets room when music is the main act
    property bool queueOpen: false
    property bool videoDocked: false
    property string mode: "full"
    readonly property int rowHeight: 64
    readonly property int dockWidth: 80  // Main.qml parks the live video here
    readonly property int dockHeight: 45
    readonly property bool roomy: width > 860
    signal reveal()
    signal toggleQueue()
    signal pickMode(string mode)
    signal fullscreen()

    height: seek.height + 14 + rowHeight
    color: Theme.surface

    TextLine {
        id: elapsed
        anchors { left: parent.left; leftMargin: 16; verticalCenter: seek.verticalCenter }
        width: Math.max(38, implicitWidth)
        text: Player.time(Player.position)
        font.pixelSize: Theme.small
        font.features: ({ "tnum": 1 })
        color: Theme.muted
    }
    SeekBar {
        id: seek
        anchors { left: elapsed.right; leftMargin: 10; right: total.left; rightMargin: 10; top: parent.top; topMargin: 12 }
        height: bar.tall && Waveform.available ? 72 : 28
        Behavior on height { NumberAnimation { duration: Theme.smooth; easing.type: Easing.OutCubic } }
    }
    TextLine {
        id: total
        anchors { right: parent.right; rightMargin: 16; verticalCenter: seek.verticalCenter }
        width: Math.max(38, implicitWidth)
        horizontalAlignment: Text.AlignRight
        text: Player.duration > 0 ? Player.time(Player.duration) : Player.active ? qsTr("Live") : "0:00"
        font.pixelSize: Theme.small
        font.features: ({ "tnum": 1 })
        color: Theme.muted
    }

    Item {
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
        height: bar.rowHeight

        AbstractButton { // what is playing; click to go to it
            id: what
            anchors { left: parent.left; leftMargin: 16; right: keys.left; rightMargin: 16; verticalCenter: parent.verticalCenter }
            height: 48
            visible: Player.active
            focusPolicy: Qt.TabFocus
            Accessible.name: qsTr("Show what is playing")
            Keys.onReturnPressed: click()
            onClicked: bar.reveal()
            background: Rectangle { color: "transparent"; radius: 4; border.width: what.visualFocus ? 2 : 0; border.color: Theme.hover }
            contentItem: Item {
                Image {
                    width: bar.dockWidth
                    height: bar.dockHeight
                    anchors.verticalCenter: parent.verticalCenter
                    fillMode: Image.PreserveAspectFit
                    horizontalAlignment: Image.AlignHCenter
                    sourceSize: Qt.size(90, 90)
                    source: "assets/just-play-it.svg"
                    visible: !Player.hasVideo && !Player.hasCover
                }
                Column {
                    anchors { left: parent.left; leftMargin: bar.videoDocked || (!Player.hasVideo && !Player.hasCover) ? bar.dockWidth + 12 : 0; right: parent.right; verticalCenter: parent.verticalCenter }
                    TextLine { width: parent.width; text: Player.title; font.weight: Font.Medium }
                    TextLine {
                        width: parent.width
                        text: Player.buffering ? qsTr("Buffering…") : Player.artist
                        visible: text !== ""
                        color: Theme.muted
                        font.pixelSize: Theme.small
                    }
                }
            }
        }

        Row {
            id: keys
            anchors.centerIn: parent
            spacing: 4
            IconButton { anchors.verticalCenter: parent.verticalCenter; visible: bar.roomy; text: qsTr("Shuffle"); hint: "S"; glyph: "shuffle"; glyphSize: 18; on: Player.shuffled; onClicked: Player.shuffled = !Player.shuffled }
            IconButton { anchors.verticalCenter: parent.verticalCenter; text: qsTr("Previous"); hint: "P"; glyph: "previous"; enabled: Player.queue.count > 0; onClicked: Player.previous() }
            AbstractButton {
                id: play
                width: 48
                height: 48
                focusPolicy: Qt.TabFocus
                enabled: Player.queue.count > 0
                opacity: enabled ? 1 : 0.5
                Accessible.name: Player.playing ? qsTr("Pause") : qsTr("Play")
                Keys.onReturnPressed: click()
                onClicked: Player.toggle()
                background: Rectangle {
                    radius: 6
                    color: play.hovered ? Theme.hover : Theme.active
                    border.width: play.visualFocus ? 2 : 0
                    border.color: Theme.text
                }
                contentItem: Item { Icon { anchors.centerIn: parent; name: Player.playing ? "pause" : "play"; size: 24 } }
            }
            IconButton { anchors.verticalCenter: parent.verticalCenter; text: qsTr("Next"); hint: "N"; glyph: "next"; enabled: Player.queue.current + 1 < Player.queue.count || Player.loop === "all"; onClicked: Player.next() }
            IconButton {
                anchors.verticalCenter: parent.verticalCenter
                visible: bar.roomy
                text: Player.loop === "off" ? qsTr("Repeat is off") : Player.loop === "all" ? qsTr("Repeating the queue") : qsTr("Repeating this item")
                hint: "R"
                glyph: "loop"
                glyphSize: 18
                on: Player.loop !== "off"
                onClicked: Player.loop = Player.loop === "off" ? "all" : Player.loop === "all" ? "one" : "off"
                TextLine { visible: Player.loop === "one"; anchors.centerIn: parent; text: "1"; font.pixelSize: 9; font.weight: Font.DemiBold; color: Theme.hover }
            }
        }

        Row {
            anchors { right: parent.right; rightMargin: 12; verticalCenter: parent.verticalCenter }
            TextLine { visible: Player.speed !== 1; anchors.verticalCenter: parent.verticalCenter; rightPadding: 6; text: Player.speed.toFixed(2).replace(/0$/, "") + "×"; color: Theme.hover; font.pixelSize: Theme.small }
            IconButton { visible: bar.roomy; text: Player.normalize ? qsTr("Volume levelling is on") : qsTr("Level out loud and quiet parts"); hint: "V"; glyph: "level"; glyphSize: 18; on: Player.normalize; onClicked: Player.normalize = !Player.normalize }
            IconButton { id: trackButton; text: qsTr("Audio, subtitles and output"); hint: "T"; glyph: "tracks"; glyphSize: 18; onClicked: trackMenu.visible ? trackMenu.close() : trackMenu.open() }
            IconButton { text: Player.muted ? qsTr("Unmute") : qsTr("Mute"); hint: "M"; glyph: Player.muted || Player.volume === 0 ? "muted" : "volume"; onClicked: Player.muted = !Player.muted }
            Slider {
                id: volume
                visible: bar.roomy
                width: 92
                height: 36
                to: 100
                stepSize: 1
                focusPolicy: Qt.TabFocus
                value: Player.volume
                onMoved: Player.volume = value
                Accessible.name: qsTr("Volume")
                background: Rectangle {
                    x: volume.leftPadding
                    anchors.verticalCenter: parent.verticalCenter
                    width: volume.availableWidth
                    height: 4
                    color: Theme.line
                    Rectangle { width: volume.visualPosition * parent.width; height: 4; color: Player.muted ? Theme.muted : Theme.active }
                }
                handle: Rectangle {
                    x: volume.leftPadding + volume.visualPosition * (volume.availableWidth - width)
                    anchors.verticalCenter: parent.verticalCenter
                    width: 6
                    height: 16
                    radius: 1
                    color: volume.visualFocus ? Theme.hover : Theme.text
                }
                WheelHandler { onWheel: e => Player.volume += e.angleDelta.y > 0 ? 5 : -5 }
            }
            IconButton { text: bar.queueOpen ? qsTr("Hide queue") : qsTr("Show queue"); hint: "Q"; glyph: "queue"; on: bar.queueOpen; onClicked: bar.toggleQueue() }
            IconButton { text: bar.mode === "theater" ? qsTr("Leave theater") : qsTr("Theater"); hint: "W"; glyph: bar.mode === "theater" ? "full" : "theater"; onClicked: bar.pickMode(bar.mode === "theater" ? "full" : "theater") }
            IconButton { text: qsTr("Mini player"); hint: "Shift+M"; glyph: "mini"; onClicked: bar.pickMode("mini") }
            IconButton { text: qsTr("Full screen"); hint: "F"; glyph: "fullscreen"; glyphSize: 18; onClicked: bar.fullscreen() }
        }
    }

    function toggleTracks() { trackMenu.visible ? trackMenu.close() : trackMenu.open() }
    readonly property bool menuOpen: trackMenu.visible
    TrackMenu { id: trackMenu; x: bar.width - width - 16; y: -height - 8 }
}
