pragma ComponentBehavior: Bound
import QtQuick

// Live engine readings. mpv is only asked while this is on screen.
Rectangle {
    id: panel
    color: Theme.surface
    readonly property var s: Player.stats
    onVisibleChanged: Player.watchStats = visible
    Component.onCompleted: Player.watchStats = visible

    function rate(bits) { return !bits ? "–" : bits >= 1e6 ? (bits / 1e6).toFixed(1) + " Mb/s" : Math.round(bits / 1e3) + " kb/s" }
    function bytes(n) { return !n ? "–" : n >= 1e9 ? (n / 1e9).toFixed(2) + " GB" : (n / 1e6).toFixed(1) + " MB" }
    function fps(n) { return n > 0 ? n.toFixed(2).replace(/\.?0+$/, "") : "–" }
    function sound(p) { return p && p.samplerate ? (p.samplerate / 1000) + " kHz, " + p["hr-channels"] + ", " + p.format : "–" }
    readonly property bool hardware: s["hwdec-current"] !== undefined && s["hwdec-current"] !== "no" && s["hwdec-current"] !== ""
    readonly property int dropped: (s["frame-drop-count"] ?? 0) + (s["decoder-frame-drop-count"] ?? 0)

    readonly property var groups: {
        const v = s["video-params"], out = []
        if (Player.hasVideo) out.push({ name: qsTr("Picture"), rows: [
            [qsTr("Frame rate"), fps(s["estimated-vf-fps"]) + (s["container-fps"] ? qsTr(" of %1 fps").arg(fps(s["container-fps"])) : "")],
            [qsTr("Dropped frames"), String(dropped), dropped > 0],
            [qsTr("Decoder"), hardware ? qsTr("Hardware (%1)").arg(s["hwdec-current"]) : qsTr("Software")],
            [qsTr("Codec"), s["video-codec"] ?? "–"],
            [qsTr("Size"), v ? v.w + " × " + v.h : "–"],
            [qsTr("Pixel format"), v ? (v["hw-pixelformat"] ?? v.pixelformat) : "–"],
            [qsTr("Colour"), v ? v.colormatrix + ", " + v.gamma : "–"],
            [qsTr("Bitrate"), rate(s["video-bitrate"])],
            [qsTr("Audio/video offset"), s.avsync !== undefined ? (s.avsync * 1000).toFixed(1) + " ms" : "–"]] })
        out.push({ name: qsTr("Sound"), rows: [
            [qsTr("Codec"), s["audio-codec"] ?? "–"],
            [qsTr("Bitrate"), rate(s["audio-bitrate"])],
            [qsTr("Source"), sound(s["audio-params"])],
            [qsTr("Output"), sound(s["audio-out-params"])],
            [qsTr("Driver"), s["current-ao"] ?? "–"],
            [qsTr("Device"), s["audio-device"] === "auto" ? qsTr("System default") : s["audio-device"] ?? "–"],
            [qsTr("Levelling"), Player.normalize ? qsTr("On") : qsTr("ReplayGain only")]] })
        out.push({ name: qsTr("File"), rows: [
            [qsTr("Container"), s["file-format"] ?? "–"],
            [qsTr("Size"), bytes(s["file-size"])],
            [qsTr("Buffered ahead"), s["demuxer-cache-duration"] !== undefined ? s["demuxer-cache-duration"].toFixed(1) + " s" : "–"]] })
        return out
    }

    Flickable {
        anchors.fill: parent
        contentHeight: column.height + 36
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        Column {
            id: column
            x: 20
            y: 18
            width: parent.width - 40
            spacing: 22
            TextLine { visible: !Player.active; width: parent.width; wrapMode: Text.Wrap; color: Theme.muted; text: qsTr("Play something to see how it is decoded.") }
            Repeater {
                model: Player.active ? panel.groups.length : 0
                Column {
                    id: group
                    required property int index
                    readonly property var info: panel.groups[index]
                    width: column.width
                    spacing: 7
                    TextLine { text: group.info?.name ?? ""; font.pixelSize: 17; font.weight: Font.DemiBold; bottomPadding: 3 }
                    Repeater {
                        model: group.info?.rows.length ?? 0
                        Item {
                            id: reading
                            required property int index
                            readonly property var row: group.info?.rows[index] ?? ["", ""]
                            width: group.width
                            height: value.height
                            TextLine { text: reading.row[0]; color: Theme.muted }
                            TextLine { id: value; x: 126; width: parent.width - x; wrapMode: Text.Wrap; text: reading.row[1]; color: reading.row[2] ? Theme.hover : Theme.text; font.weight: reading.row[2] ? Font.DemiBold : Font.Normal; font.features: ({ "tnum": 1 }) }
                        }
                    }
                }
            }
        }
    }
}
