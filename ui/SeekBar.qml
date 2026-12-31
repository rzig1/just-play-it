import QtQuick

// The waveform is the seek bar. Streams and long films fall back to a plain track.
Item {
    id: bar
    readonly property double progress: Player.duration > 0 ? Player.position / Player.duration : 0
    readonly property double shown: area.pressed ? area.at : progress
    enabled: Player.active && Player.duration > 0
    Accessible.role: Accessible.Slider
    Accessible.name: qsTr("Position")

    WaveformItem {
        anchors.fill: parent
        visible: Waveform.available
        progress: bar.shown
        played: Theme.active
        unplayed: Theme.bars
    }
    Rectangle {
        visible: !Waveform.available
        anchors.verticalCenter: parent.verticalCenter
        width: parent.width
        height: area.containsMouse || area.pressed ? 6 : 4
        color: Theme.line
        Rectangle { width: parent.width * bar.shown; height: parent.height; color: Theme.active }
    }
    Rectangle { // playhead
        visible: bar.enabled
        x: Math.round(bar.shown * (bar.width - width))
        anchors.verticalCenter: parent.verticalCenter
        width: 2
        height: Waveform.available ? parent.height : 16
        color: Theme.text
    }
    Rectangle { // time under the pointer
        visible: area.containsMouse || area.pressed
        x: Math.max(0, Math.min(bar.width - width, area.at * bar.width - width / 2))
        y: -height - 4
        width: stamp.implicitWidth + 12
        height: 22
        radius: 3
        color: Theme.raised
        TextLine { id: stamp; anchors.centerIn: parent; font.pixelSize: Theme.small; text: Player.time(area.at * Player.duration) }
    }
    MouseArea {
        id: area
        readonly property double at: Math.max(0, Math.min(1, mouseX / width))
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onPressed: Player.seekTo(at * Player.duration, false)
        onPositionChanged: if (pressed) scrub.start()
        onReleased: { scrub.stop(); Player.seekTo(at * Player.duration, true) }
    }
    Timer { id: scrub; interval: 40; onTriggered: if (area.pressed) Player.seekTo(area.at * Player.duration, false) }
}
