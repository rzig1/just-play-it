pragma Singleton
import QtQuick

QtObject {
    readonly property color canvas: "#0B1315"
    readonly property color surface: "#121E22"
    readonly property color raised: "#1B2B31"
    readonly property color line: "#24363D"
    readonly property color active: "#088395"
    readonly property color hover: "#0A9BB0"
    readonly property color button: "#076C7B" // the accent, darkened until text on it passes 4.5:1
    readonly property color text: "#E8F1F2"
    readonly property color muted: "#9DB2B8"
    readonly property color bars: "#34505A"

    readonly property int small: 12
    readonly property int body: 14
    readonly property int heading: 22
    readonly property int display: 40

    readonly property int fast: 110
    readonly property int smooth: 180
}
