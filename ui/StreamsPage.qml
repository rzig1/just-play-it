import QtQuick
import QtQuick.Controls.Basic

FocusScope {
    id: page
    readonly property bool usable: Streams.valid(address.text)
    function keep() { if (Streams.add(name.text, address.text)) { address.text = ""; name.text = ""; list.forceActiveFocus() } }

    TextLine { id: title; x: 24; y: 18; height: 36; verticalAlignment: Text.AlignVCenter; text: qsTr("Streams"); font.pixelSize: Theme.heading; font.weight: Font.DemiBold }
    Row {
        id: form
        anchors { left: parent.left; right: parent.right; top: title.bottom; margins: 24; topMargin: 14 }
        spacing: 8
        Field { id: address; width: parent.width - name.width - play.width - save.width - 24; placeholderText: qsTr("Stream address, like https://… or rtsp://…"); Keys.onReturnPressed: if (page.usable) Player.open([text.trim()]) }
        Field { id: name; width: page.width > 680 ? 160 : 100; placeholderText: qsTr("Name"); Keys.onReturnPressed: page.keep() }
        TextButton { id: play; text: qsTr("Play"); primary: true; enabled: page.usable; onClicked: Player.open([address.text.trim()]) }
        TextButton { id: save; text: qsTr("Save"); enabled: page.usable; onClicked: page.keep() }
    }
    MediaList {
        id: list
        anchors { top: form.bottom; topMargin: 14; left: parent.left; right: parent.right; bottom: parent.bottom; margins: 14 }
        model: Streams
        removable: true
        onPlay: row => Streams.play(row)
        onRemoveRow: row => Streams.remove(row)
    }
    TextLine { anchors.centerIn: list; width: Math.min(420, parent.width - 48); wrapMode: Text.Wrap; horizontalAlignment: Text.AlignHCenter; visible: Streams.count === 0; text: qsTr("Paste a radio or video stream address above. Save it to keep it in this list."); color: Theme.muted; font.pixelSize: 16 }
    onActiveFocusChanged: if (activeFocus && !address.activeFocus && !name.activeFocus) (Streams.count > 0 ? list : address).forceActiveFocus()
}
