import QtQuick
import QtQuick.Shapes
import OmaSalon

// The person in the chair. Drawn from back to front, in stage points with (0, 0) in the middle of the face.
Item {
    id: person
    property Chair chair
    property url folder
    property real pixels: 1
    readonly property var about: chair.character
    readonly property var art: about.art ?? [0, 0, 0, 0]

    // A blink now and then, only while somebody is there to see it.
    property bool blinking: false
    Timer {
        running: Qt.application.state === Qt.ApplicationActive
        repeat: true
        interval: 3500
        onRunningChanged: person.blinking = false
        onTriggered: {
            person.blinking = !person.blinking
            interval = person.blinking ? 130 : 2500 + Math.random() * 3500
        }
    }

    component Part: Image {
        property string file
        x: person.art[0]; y: person.art[1]; width: person.art[2]; height: person.art[3]
        source: person.about.art ? person.folder + "/" + file + ".svg" : ""
        sourceSize: Qt.size(Math.round(width * person.pixels), Math.round(height * person.pixels))
    }

    HairLayer { chair: person.chair; depth: 0; pixels: person.pixels }
    Part { file: "body" }
    Part { file: "face" }
    Repeater {
        model: person.about.irises ?? []
        Image {
            required property var modelData
            readonly property real size: person.about.irisSize
            // The eyes follow the tool, and look straight ahead when there is none.
            readonly property real dx: person.chair.busy ? person.chair.at.x - modelData[0] : 0
            readonly property real dy: person.chair.busy ? person.chair.at.y - modelData[1] : 0
            readonly property real far: Math.max(120, Math.hypot(dx, dy))
            x: modelData[0] - size / 2 + dx / far * 4
            y: modelData[1] - size / 2 + dy / far * 6
            width: size; height: size
            source: person.folder + "/iris.svg"
            sourceSize: Qt.size(size * 3, size * 3)
        }
    }
    Part { file: "closed"; visible: person.blinking }
    Part { file: "glasses" }
    // The hair on the scalp, under the strands: it takes the colour of the roots.
    Shape {
        id: cap
        preferredRendererType: Shape.CurveRenderer
        // The outline is in the units of the drawings, which are half a stage point.
        readonly property real unit: person.art[2] / 880
        readonly property real half: person.about.hair ? person.about.hair.head[2] / unit : 1
        transformOrigin: Item.TopLeft
        scale: unit
        visible: person.about.cap !== undefined
        ShapePath {
            strokeColor: "transparent"
            fillGradient: LinearGradient {
                x1: -cap.half; y1: 0
                x2: cap.half; y2: 0
                GradientStop { position: 0.06; color: person.chair.crown[0] ?? "transparent" }
                GradientStop { position: 0.17; color: person.chair.crown[1] ?? "transparent" }
                GradientStop { position: 0.28; color: person.chair.crown[2] ?? "transparent" }
                GradientStop { position: 0.39; color: person.chair.crown[3] ?? "transparent" }
                GradientStop { position: 0.50; color: person.chair.crown[4] ?? "transparent" }
                GradientStop { position: 0.61; color: person.chair.crown[5] ?? "transparent" }
                GradientStop { position: 0.72; color: person.chair.crown[6] ?? "transparent" }
                GradientStop { position: 0.83; color: person.chair.crown[7] ?? "transparent" }
                GradientStop { position: 0.94; color: person.chair.crown[8] ?? "transparent" }
            }
            PathSvg { path: person.about.cap ?? "" }
        }
    }
    HairLayer { chair: person.chair; depth: 1; pixels: person.pixels }
    HairLayer { chair: person.chair; depth: 2; pixels: person.pixels }
}
