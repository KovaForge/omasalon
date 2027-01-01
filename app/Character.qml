import QtQuick
import OmaSalon

// The person in the chair. Drawn from back to front, in stage points with (0, 0) in the middle of the face.
Item {
    id: person
    property Chair chair
    property url folder
    property real pixels: 1
    readonly property var about: chair.character
    readonly property var art: about.art ?? [0, 0, 0, 0]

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
    Part { file: "glasses" }
    Part { file: "cap" }
    HairLayer { chair: person.chair; depth: 1; pixels: person.pixels }
    HairLayer { chair: person.chair; depth: 2; pixels: person.pixels }
}
