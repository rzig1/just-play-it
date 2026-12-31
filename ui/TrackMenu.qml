pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Dialogs

Popup {
    id: menu
    width: 320
    height: Math.min(460, list.contentHeight + 16)
    padding: 8
    background: Rectangle { color: Theme.raised; radius: 6; border.color: Theme.line }

    readonly property var rows: {
        const out = []
        const of = type => Player.tracks.filter(t => t.type === type)
        const audio = of("audio"), subs = of("sub")
        if (audio.length) {
            out.push({ head: qsTr("Audio track") })
            for (const t of audio) out.push({ text: t.label, detail: t.detail, on: t.selected, run: () => Player.selectTrack("audio", t.id) })
        }
        if (Player.hasVideo) {
            out.push({ head: qsTr("Subtitles") })
            out.push({ text: qsTr("Off"), detail: "", on: !subs.some(t => t.selected), run: () => Player.selectTrack("sub", -1) })
            for (const t of subs) out.push({ text: t.label, detail: t.detail, on: t.selected, run: () => Player.selectTrack("sub", t.id) })
            out.push({ text: qsTr("Load a subtitle file…"), detail: "", on: false, run: () => subtitleDialog.open() })
        }
        out.push({ head: qsTr("Play sound through") })
        for (const d of Player.audioDevices) {
            // mpv lists every backend; PipeWire already covers the hardware.
            if (d.name !== "auto" && !d.name.startsWith("pipewire/")) continue
            out.push({ text: d.name === "auto" ? qsTr("System default") : d.description, detail: "", on: Player.audioDevice === d.name, run: () => Player.selectAudioDevice(d.name) })
        }
        return out
    }

    FileDialog {
        id: subtitleDialog
        nameFilters: [qsTr("Subtitles (*.srt *.ass *.ssa *.vtt *.sub *.sup)")]
        onAccepted: Player.addSubtitle(selectedFile)
    }

    contentItem: ListView {
        id: list
        clip: true
        focus: true
        model: menu.rows
        boundsBehavior: Flickable.StopAtBounds
        delegate: AbstractButton {
            id: row
            required property var modelData
            readonly property bool heading: modelData.head !== undefined
            width: ListView.view.width
            height: heading ? 34 : 32
            enabled: !heading
            focusPolicy: Qt.TabFocus
            Accessible.name: modelData.head ?? modelData.text
            Keys.onReturnPressed: click()
            onClicked: modelData.run()
            background: Rectangle { radius: 3; color: row.hovered ? Theme.line : "transparent"; border.width: row.visualFocus ? 2 : 0; border.color: Theme.hover }
            contentItem: Item {
                TextLine {
                    visible: row.heading
                    anchors { left: parent.left; leftMargin: 8; bottom: parent.bottom; bottomMargin: 4 }
                    text: row.modelData.head ?? ""
                    color: Theme.muted
                    font.pixelSize: Theme.small
                }
                Icon { visible: row.modelData.on === true; x: 8; anchors.verticalCenter: parent.verticalCenter; name: "marker"; size: 12; color: Theme.hover }
                TextLine { visible: !row.heading; anchors { left: parent.left; leftMargin: 28; right: detail.left; rightMargin: 8; verticalCenter: parent.verticalCenter } text: row.modelData.text ?? "" }
                TextLine { id: detail; anchors { right: parent.right; rightMargin: 8; verticalCenter: parent.verticalCenter } text: row.modelData.detail ?? ""; color: Theme.muted; font.pixelSize: Theme.small }
            }
        }
    }
}
