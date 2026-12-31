import QtQuick
import QtQuick.Shapes

// Angular line icons on a 24-unit grid. Names ending in the `solid` list are filled.
Item {
    id: icon
    property string name
    property color color: Theme.text
    property int size: 20
    readonly property bool solid: ["play", "pause", "next", "previous", "marker"].includes(name)
    readonly property var paths: ({
        play: "M7 4L20 12L7 20Z",
        marker: "M7 4L20 12L7 20Z",
        pause: "M6 5H10V19H6Z M14 5H18V19H14Z",
        next: "M5 5L15.5 12L5 19Z M16.5 5H19.5V19H16.5Z",
        previous: "M19 5L8.5 12L19 19Z M4.5 5H7.5V19H4.5Z",
        now: "M7 4.5L19.5 12L7 19.5Z",
        library: "M5 4V20 M10 4V20 M14 5L19 20",
        folder: "M3 19V5H9L11.5 8H21V19Z",
        queue: "M4 6H20 M4 12H12 M4 18H12 M16 11.5L21.5 15.5L16 19.5Z",
        playlist: "M4 6H20 M4 12H12 M4 18H12 M16 11.5L21.5 15.5L16 19.5Z",
        stream: "M12 11V13 M8.5 15.5A5 5 0 0 1 8.5 8.5 M15.5 8.5A5 5 0 0 1 15.5 15.5 M5.5 18.5A9.2 9.2 0 0 1 5.5 5.5 M18.5 5.5A9.2 9.2 0 0 1 18.5 18.5",
        inspector: "M3 12H7L10 5L14 19L17 12H21",
        search: "M10.5 4A6.5 6.5 0 0 1 10.5 17A6.5 6.5 0 0 1 10.5 4Z M15.5 15.5L20 20",
        shuffle: "M4 7H7L16 17H20 M4 17H7L9.5 14.2 M13.5 9.8L16 7H20 M17.5 4.5L20 7L17.5 9.5 M17.5 14.5L20 17L17.5 19.5",
        loop: "M17 3L20 6L17 9 M20 6H4V12 M7 21L4 18L7 15 M4 18H20V12",
        volume: "M4 9H8L13 5V19L8 15H4Z M16 9A4.2 4.2 0 0 1 16 15 M18.5 6.5A8 8 0 0 1 18.5 17.5",
        muted: "M4 9H8L13 5V19L8 15H4Z M16.5 9.5L21.5 14.5 M21.5 9.5L16.5 14.5",
        level: "M4 10V14 M8 7V17 M12 4V20 M16 7V17 M20 10V14",
        tracks: "M3 5H21V19H3Z M6.5 11.5H11 M13.5 11.5H17.5 M6.5 15.5H14",
        full: "M3 5H21V19H3Z M8 5V19",
        theater: "M3 6H21V18H3Z",
        mini: "M3 5H21V19H3Z M12 12H18V16H12Z",
        fullscreen: "M4 9V4H9 M15 4H20V9 M20 15V20H15 M9 20H4V15",
        close: "M6 6L18 18 M18 6L6 18",
        up: "M12 20V5 M6 11L12 5L18 11",
        plus: "M12 5V19 M5 12H19",
        after: "M4 6H20 M4 18H20 M4 9.5L8.5 12L4 14.5",
        command: "M5 7L10 12L5 17 M12 17H19",
        audio: "M9 17.5V6L19 4V15.5 M9 17.5A2.5 2.5 0 1 1 4 17.5A2.5 2.5 0 1 1 9 17.5 M19 15.5A2.5 2.5 0 1 1 14 15.5A2.5 2.5 0 1 1 19 15.5",
        video: "M3 5H21V19H3Z M10 9L15 12L10 15Z",
        save: "M12 4V15 M7 10.5L12 15L17 10.5 M4 20H20",
        grip: "M5 9H19 M5 15H19",
        help: "M8.5 9A3.5 3.5 0 1 1 12 12.5V14.5 M12 18V18.6"
    })
    implicitWidth: size
    implicitHeight: size

    Shape {
        width: 24
        height: 24
        scale: icon.size / 24
        transformOrigin: Item.TopLeft
        preferredRendererType: Shape.CurveRenderer
        ShapePath {
            strokeColor: icon.solid ? "transparent" : icon.color
            strokeWidth: icon.solid ? -1 : 1.8
            fillColor: icon.solid ? icon.color : "transparent"
            capStyle: ShapePath.FlatCap
            joinStyle: ShapePath.MiterJoin
            PathSvg { path: icon.paths[icon.name] ?? "" }
        }
    }
}
