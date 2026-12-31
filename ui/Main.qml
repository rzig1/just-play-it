pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Dialogs

Window {
    id: win
    property string mode: "full"       // full, theater, mini, inspector
    property bool fullscreen: false
    property string page: "now"        // now, library, folders, queue, streams
    property bool queueOpen: false
    property int queueWidth: 340

    readonly property bool mini: mode === "mini"
    readonly property bool immersive: !mini && (mode === "theater" || fullscreen)
    readonly property bool onNow: page === "now" || immersive || mini
    readonly property bool overlay: jump.visible || sheet.visible
    readonly property bool chrome: !immersive || awake.running || transport.menuOpen || transportHover.hovered || queueOpen

    width: 1120
    height: 700
    minimumWidth: mini ? 320 : 720
    minimumHeight: mini ? 84 : 460
    visible: true
    color: Theme.canvas
    title: Player.active ? Player.title : "Just Play It"
    palette { window: Theme.canvas; base: Theme.surface; text: Theme.text; windowText: Theme.text; toolTipBase: Theme.raised; toolTipText: Theme.text; highlight: Theme.active }

    // ---- moving around

    function go(target) {
        if (mini) setMode("full")
        if (target !== "now") {
            if (immersive) { setFullscreen(false); if (mode === "theater") mode = "full" }
            if (mode === "inspector") mode = "full"
        }
        if (target === "folders" && page !== "folders" && width > 960) queueOpen = true
        if (target === "queue") queueOpen = false
        page = target
        focusPage()
    }
    function focusPage() { (page === "now" ? keyHome : pages.current).forceActiveFocus() }
    function toggleQueue() {
        if (mini) setMode("full")
        if (page === "queue" && !immersive) return go("now")
        queueOpen = !queueOpen
        if (queueOpen) queuePane.focusList(); else focusPage()
    }

    property size fullSize: Qt.size(1120, 700)
    function setMode(next) {
        if (next === mode) return
        if (next === "mini") {
            setFullscreen(false)
            showNormal()
            fullSize = Qt.size(width, height)
        }
        const leavingMini = mode === "mini"
        mode = next
        if (next === "mini") {
            flags = Qt.Window | Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint
            width = 420
            height = Player.hasVideo ? Math.round(420 / Math.max(0.6, Player.aspect)) : 84
        } else if (leavingMini) {
            flags = Qt.Window
            width = fullSize.width
            height = fullSize.height
            resize.restart()
        }
        if (next !== "full") page = "now"
        awake.restart()
        focusPage()
    }
    // Changing the frame makes the compositor answer with the old size once; ask again after that.
    Timer { id: resize; interval: 120; onTriggered: if (!win.mini && !win.fullscreen) { win.width = win.fullSize.width; win.height = win.fullSize.height } }
    property int before: Window.Windowed
    function setFullscreen(on) {
        if (on === fullscreen) return
        if (on) { if (mini) setMode("full"); before = visibility === Window.Maximized ? Window.Maximized : Window.Windowed }
        fullscreen = on
        visibility = on ? Window.FullScreen : before
        awake.restart()
        focusPage()
    }
    function back() { // Esc undoes the most recent layer
        if (jump.visible) jump.close()
        else if (sheet.visible) sheet.close()
        else if (fullscreen) setFullscreen(false)
        else if (mode !== "full") setMode("full")
        else if (page !== "now") go("now")
        else if (queueOpen) toggleQueue()
        focusPage()
    }
    function setSpeed(step) { Player.speed = Math.round((Player.speed + step) * 20) / 20; toast.show(qsTr("Speed %1×").arg(Player.speed + step)) }
    function setVolume(step) { Player.volume += step; toast.show(qsTr("Volume %1%").arg(Math.max(0, Math.min(100, Math.round(Player.volume + step))))) }

    // One table feeds the shortcuts, the palette and the shortcut sheet.
    readonly property var commands: [
        { name: qsTr("Play or pause"), keys: "Space", seq: ["Space", "K", "Media Play", "Media Pause", "Toggle Media Play/Pause"], run: () => Player.toggle() },
        { name: qsTr("Back 5 seconds"), keys: "J or ←", seq: ["J", "Left"], repeat: true, run: () => Player.seekBy(-5) },
        { name: qsTr("Forward 5 seconds"), keys: "L or →", seq: ["L", "Right"], repeat: true, run: () => Player.seekBy(5) },
        { name: qsTr("Back 1 minute"), keys: "Shift+←", seq: ["Shift+J", "Shift+Left"], repeat: true, run: () => Player.seekBy(-60) },
        { name: qsTr("Forward 1 minute"), keys: "Shift+→", seq: ["Shift+L", "Shift+Right"], repeat: true, run: () => Player.seekBy(60) },
        { name: qsTr("Next in queue"), keys: "N", seq: ["N", "Media Next"], run: () => Player.next() },
        { name: qsTr("Previous in queue"), keys: "P", seq: ["P", "Media Previous"], run: () => Player.previous() },
        { name: qsTr("Volume up"), keys: "+ or ↑", seq: ["+", "="], repeat: true, run: () => win.setVolume(5) },
        { name: qsTr("Volume down"), keys: "− or ↓", seq: ["-"], repeat: true, run: () => win.setVolume(-5) },
        { name: qsTr("Mute"), keys: "M", seq: ["M"], run: () => Player.muted = !Player.muted },
        { name: qsTr("Volume levelling"), keys: "V", seq: ["V"], run: () => { Player.normalize = !Player.normalize; toast.show(Player.normalize ? qsTr("Volume levelling on") : qsTr("Volume levelling off")) } },
        { name: qsTr("Full screen"), keys: "F", seq: ["F", "F11"], run: () => win.setFullscreen(!win.fullscreen) },
        { name: qsTr("Theater view"), keys: "W", seq: ["W"], run: () => win.setMode(win.mode === "theater" ? "full" : "theater") },
        { name: qsTr("Mini player"), keys: "Shift+M", seq: ["Shift+M"], run: () => win.setMode(win.mini ? "full" : "mini") },
        { name: qsTr("Inspector"), keys: "I", seq: ["I", "Ctrl+6"], run: () => win.setMode(win.mode === "inspector" ? "full" : "inspector") },
        { name: qsTr("Show or hide the queue"), keys: "Q", seq: ["Q"], run: () => win.toggleQueue() },
        { name: qsTr("Audio, subtitles and output"), keys: "T", seq: ["T"], run: () => { if (win.mini) win.setMode("full"); transport.toggleTracks() } },
        { name: qsTr("Shuffle"), keys: "S", seq: ["S"], run: () => { Player.shuffled = !Player.shuffled; toast.show(Player.shuffled ? qsTr("Shuffle on") : qsTr("Shuffle off")) } },
        { name: qsTr("Repeat"), keys: "R", seq: ["R"], run: () => { const n = Player.loop === "off" ? "all" : Player.loop === "all" ? "one" : "off"; Player.loop = n; toast.show(n === "off" ? qsTr("Repeat off") : n === "all" ? qsTr("Repeating the queue") : qsTr("Repeating this item")) } },
        { name: qsTr("Slower"), keys: "[", seq: ["["], run: () => win.setSpeed(-0.1) },
        { name: qsTr("Faster"), keys: "]", seq: ["]"], run: () => win.setSpeed(0.1) },
        { name: qsTr("Previous frame"), keys: ",", seq: [","], repeat: true, run: () => Player.frameStep(false) },
        { name: qsTr("Next frame"), keys: ".", seq: ["."], repeat: true, run: () => Player.frameStep(true) },
        { name: qsTr("Go to now playing"), keys: "Ctrl+1", seq: ["Ctrl+1"], run: () => { if (win.mode === "inspector") win.setMode("full"); win.go("now") } },
        { name: qsTr("Go to library"), keys: "Ctrl+2", seq: ["Ctrl+2"], run: () => win.go("library") },
        { name: qsTr("Go to folders"), keys: "Ctrl+3", seq: ["Ctrl+3"], run: () => win.go("folders") },
        { name: qsTr("Go to queue"), keys: "Ctrl+4", seq: ["Ctrl+4"], run: () => win.go("queue") },
        { name: qsTr("Go to streams"), keys: "Ctrl+5", seq: ["Ctrl+5"], run: () => win.go("streams") },
        { name: qsTr("Find anything"), keys: "Ctrl+K or /", seq: ["Ctrl+K", "/"], run: () => { if (win.mini) win.setMode("full"); jump.open() } },
        { name: qsTr("Open files"), keys: "Ctrl+O", seq: ["Ctrl+O"], run: () => fileDialog.open() },
        { name: qsTr("Open folder"), keys: "Ctrl+Shift+O", seq: ["Ctrl+Shift+O"], run: () => { folderDialog.library = false; folderDialog.open() } },
        { name: qsTr("Add a folder to the library"), run: () => { folderDialog.library = true; folderDialog.open() } },
        { name: qsTr("Scan library for changes"), keys: "F5", seq: ["F5"], run: () => Library.rescan() },
        { name: qsTr("Resume last queue"), run: () => Player.resumeLastQueue() },
        { name: qsTr("Clear the queue"), run: () => Player.clearQueue() },
        { name: qsTr("Normal speed"), run: () => Player.speed = 1 },
        { name: qsTr("Keyboard shortcuts"), keys: "? or F1", seq: ["?", "Shift+?", "F1"], run: () => sheet.open() },
        { name: qsTr("Quit"), keys: "Ctrl+Q", seq: ["Ctrl+Q"], run: () => Qt.quit() }
    ]
    Repeater {
        model: win.commands.filter(c => c.seq)
        Item {
            id: binding
            required property var modelData
            Shortcut {
                sequences: binding.modelData.seq
                autoRepeat: binding.modelData.repeat === true
                enabled: !win.overlay
                onActivated: binding.modelData.run()
            }
        }
    }
    Shortcut { sequence: "Esc"; enabled: !win.overlay; onActivated: win.back() }

    Component.onCompleted: {
        Finder.commands = commands.map(c => ({ name: c.name, keys: c.keys ?? "" }))
        const start = mode
        if (start === "mini") { mode = "full"; setMode("mini") }
        if (fullscreen) { fullscreen = false; setFullscreen(true) }
        awake.restart()
        keyHome.forceActiveFocus()
    }

    // ---- layers, back to front

    Item { // holds the focus on Now Playing, where ↑ and ↓ change the volume
        id: keyHome
        Keys.onUpPressed: win.setVolume(5)
        Keys.onDownPressed: win.setVolume(-5)
    }

    MpvItem {
        id: video
        // One surface for the whole session: only its geometry changes, so playback never restarts.
        readonly property bool shown: Player.active && (Player.hasVideo || Player.hasCover)
        readonly property bool docked: shown && !win.onNow
        readonly property double cover: Math.min(1, 1 / Player.aspect)
        z: !shown ? -2 : docked ? 3 : 0
        x: !shown ? 0 : docked ? transport.x + 16 + (transport.dockWidth - width) / 2 : Player.hasVideo ? stage.x : win.mini ? 12 : stage.x + now.artX
        y: !shown ? 0
           : docked ? transport.y + transport.height - transport.rowHeight + (transport.rowHeight - transport.dockHeight) / 2
           : Player.hasVideo ? stage.y : win.mini ? 12 : Math.round(stage.y + (stage.height - height) / 2)
        width: !shown ? 2 : docked ? (Player.hasVideo ? transport.dockWidth : Math.min(transport.dockWidth, transport.dockHeight * Player.aspect)) : Player.hasVideo ? stage.width : win.mini ? 60 : now.art
        height: !shown ? 2 : docked ? transport.dockHeight : Player.hasVideo ? stage.height : win.mini ? 60 : Math.round(now.art * cover)
    }
    Rectangle { anchors.fill: parent; z: -1; color: Theme.canvas }

    Item { // the area video may use
        id: stage
        x: win.immersive || win.mini ? 0 : rail.width
        y: 0
        width: (inspector.visible ? inspector.x : queueFrame.visible && !win.immersive ? queueFrame.x : win.width) - x
        height: win.immersive || win.mini ? win.height : transport.y

        NowPlaying {
            id: now
            z: -1
            anchors.fill: parent
            visible: win.onNow && !win.mini
            onOpenFiles: fileDialog.open()
            onOpenFolder: { folderDialog.library = false; folderDialog.open() }
        }
        Rectangle { anchors.fill: parent; color: "black"; visible: win.mini && Player.hasVideo; z: -1 }
        MouseArea {
            anchors.fill: parent
            visible: win.onNow && !win.mini && Player.hasVideo
            onClicked: { win.focusPage(); awake.restart() }
            onDoubleClicked: win.setFullscreen(!win.fullscreen)
            onWheel: e => win.setVolume(e.angleDelta.y > 0 ? 5 : -5)
        }
        Item {
            id: pages
            anchors.fill: parent
            visible: !win.onNow
            readonly property Item current: win.page === "library" ? library.item : win.page === "folders" ? folders.item : win.page === "queue" ? queuePage.item : win.page === "streams" ? streams.item : keyHome
            // Each page is built the first time it is opened, then kept.
            component Lazy: Loader {
                property string name
                property bool used: false
                anchors.fill: parent
                visible: win.page === name
                onVisibleChanged: if (visible) used = true
                active: used || win.page === name
            }
            Lazy { id: library; name: "library"; sourceComponent: LibraryPage { onAddFolder: { folderDialog.library = true; folderDialog.open() } } }
            Lazy { id: folders; name: "folders"; sourceComponent: FoldersPage {} }
            Lazy { id: queuePage; name: "queue"; sourceComponent: QueuePane {} }
            Lazy { id: streams; name: "streams"; sourceComponent: StreamsPage {} }
        }
    }
    // Items inside `stage` sit above the video; let it show through on Now Playing.
    Binding { target: stage; property: "z"; value: win.onNow && video.shown ? -0.5 : 1 }

    Rail {
        id: rail
        z: 2
        visible: !win.immersive && !win.mini
        anchors { top: parent.top; bottom: parent.bottom }
        page: win.page
        inspecting: win.mode === "inspector"
        onGo: target => { if (target === "now" && win.mode === "inspector") win.setMode("full"); win.go(target) }
        onInspect: win.setMode("inspector")
        onFind: jump.open()
        onHelp: sheet.open()
    }

    Transport {
        id: transport
        z: 2
        x: win.immersive ? 0 : rail.width
        width: win.width - x
        y: win.height - height
        color: win.immersive ? Qt.alpha(Theme.surface, 0.94) : Theme.surface
        tall: win.onNow && !Player.hasVideo
        queueOpen: win.queueOpen
        videoDocked: video.docked
        mode: win.mode
        opacity: win.chrome ? 1 : 0
        visible: !win.mini && opacity > 0
        Behavior on opacity { NumberAnimation { duration: Theme.smooth } }
        HoverHandler { id: transportHover }
        onReveal: win.go("now")
        onToggleQueue: win.toggleQueue()
        onPickMode: m => win.setMode(m)
        onFullscreen: win.setFullscreen(!win.fullscreen)
    }

    InspectorPanel {
        id: inspector
        z: 2
        visible: win.mode === "inspector" && !win.mini
        width: 320
        anchors { right: parent.right; top: parent.top }
        height: win.fullscreen ? win.height - transport.height : transport.y
    }

    Rectangle { // the split pane
        id: queueFrame
        z: 2
        visible: win.queueOpen && !win.mini && win.page !== "queue" && !inspector.visible
        x: win.width - width
        width: Math.max(260, Math.min(win.queueWidth, win.width * 0.5))
        height: win.height - transport.height
        color: win.immersive ? Qt.alpha(Theme.surface, 0.96) : Theme.surface
        QueuePane { id: queuePane; anchors.fill: parent }
        MouseArea {
            x: -4
            width: 8
            height: parent.height
            cursorShape: Qt.SplitHCursor
            preventStealing: true
            onPositionChanged: e => { if (pressed) win.queueWidth = win.width - mapToItem(null, e.x, 0).x }
            Rectangle { anchors.centerIn: parent; width: 2; height: parent.height; color: Theme.active; visible: parent.pressed || splitHover.hovered }
            HoverHandler { id: splitHover }
        }
    }

    MiniPlayer { z: 2; anchors.fill: parent; visible: win.mini; onRestore: win.setMode("full"); onDragWindow: win.startSystemMove() }

    // Theater and full screen: controls sleep with the pointer.
    Timer { id: awake; interval: 2200 }
    HoverHandler {
        id: pointer
        property point last
        onPointChanged: if (Math.abs(point.position.x - last.x) + Math.abs(point.position.y - last.y) > 2) { last = point.position; awake.restart() }
        cursorShape: win.immersive && !win.chrome && !win.overlay ? Qt.BlankCursor : undefined
    }

    Rectangle {
        id: toast
        function show(message) { note.text = message; opacity = 1; hide.restart() }
        z: 5
        anchors.horizontalCenter: parent.horizontalCenter
        y: 20
        width: Math.min(win.width - 32, note.implicitWidth + 32)
        height: 38
        radius: 4
        color: Theme.raised
        border.color: Theme.line
        opacity: 0
        visible: opacity > 0
        Behavior on opacity { NumberAnimation { duration: Theme.fast } }
        TextLine { id: note; anchors.centerIn: parent; width: Math.min(implicitWidth, parent.width - 24); Accessible.role: Accessible.AlertMessage }
        Timer { id: hide; interval: Math.max(1400, note.text.length * 60); onTriggered: toast.opacity = 0 }
        Connections { target: Player; function onNotice(text) { toast.show(text) } }
    }

    DropArea {
        id: drop
        z: 6
        anchors.fill: parent
        onEntered: e => e.accepted = e.hasUrls || e.hasText
        onDropped: e => {
            const place = queueFrame.visible && e.x > queueFrame.x || win.page === "queue" ? Player.Append : Player.Replace
            if (e.hasUrls) Player.openUrls(e.urls, place)
            else if (Streams.valid(e.text)) Player.open([e.text.trim()], place)
            e.accept(Qt.CopyAction)
        }
        Rectangle {
            anchors.fill: parent
            visible: drop.containsDrag
            color: Qt.alpha(Theme.canvas, 0.8)
            border { width: 3; color: Theme.active }
            TextLine { anchors.centerIn: parent; font.pixelSize: Theme.heading; font.weight: Font.DemiBold; text: queueFrame.visible && drop.drag.x > queueFrame.x || win.page === "queue" ? qsTr("Drop to add to the queue") : qsTr("Drop to play") }
        }
    }

    QuickJump {
        id: jump
        z: 7
        onVisibleChanged: if (!visible) win.focusPage()
        onChosen: (item, queue) => {
            const place = queue ? Player.Append : Player.Replace
            if (item.kind === "command") win.commands[item.index].run()
            else if (item.kind === "queue") Player.playIndex(item.index)
            else if (item.kind === "folder" && !queue) { Browser.folder = item.path; win.go("folders") }
            else Player.open([item.path], place)
        }
    }
    KeySheet { id: sheet; z: 7; commands: win.commands; onVisibleChanged: if (!visible) win.focusPage() }

    FileDialog {
        id: fileDialog
        fileMode: FileDialog.OpenFiles
        nameFilters: [qsTr("Media files (*.mp4 *.mkv *.webm *.avi *.mov *.m4v *.ts *.flac *.mp3 *.wav *.ogg *.opus *.m4a *.aac *.m3u *.m3u8 *.pls)"), qsTr("All files (*)")]
        onAccepted: Player.openUrls(selectedFiles)
    }
    FolderDialog {
        id: folderDialog
        property bool library: false
        onAccepted: library ? Library.addRoot(selectedFolder) : Player.openUrls([selectedFolder])
    }
}
