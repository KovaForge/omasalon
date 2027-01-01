import QtQuick
import OmaSalon

// A visitor in the chair, drawn from back to front as the data lists the parts. (0, 0) is the middle of the face,
// in stage points. The drawings are made smaller for a child; the hair comes from the core and already is.
Item {
    id: person
    property Chair chair
    property url folder
    property real pixels: 1
    property Item ground: person // where cut hair and what was clipped to it come to lie
    readonly property var about: chair.character
    readonly property var art: about.art
    readonly property real size: about.scale
    readonly property var moods: ["smile", "calm", "surprise", "delight"]

    // Smile or calm for a while, and now and then a short reaction on top.
    property string resting: "smile"
    property string reaction: ""
    property bool gazing: false       // the look in the mirror, for as long as this lasts
    property bool pleased: false      // and the delight at what is in it
    property point gaze              // where the eyes go then, in stage points from the face
    readonly property string mood: pleased ? "delight" : gazing ? "smile" : reaction || resting
    property bool blinking: false
    property int looks: 0 // counts the changes of the hair
    property int taken: 0 // strands cut in this stroke
    property var dyedWith: null

    function react(what: string, chance: real) {
        if (Math.random() < chance) {
            reaction = what
            after.restart()
        }
    }
    Timer { // never a steady rhythm
        running: Qt.application.state === Qt.ApplicationActive
        repeat: true
        interval: 4000
        onTriggered: {
            person.resting = Math.random() < person.about.smiles ? "smile" : "calm"
            interval = 4000 + Math.random() * 8000
        }
    }
    Timer { id: after; interval: 1400; onTriggered: person.reaction = "" }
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
    Connections {
        target: person.chair
        function onUsed(tool, first, strands, moved) {
            if (first)
                person.taken = 0
            if (tool === "cut" && strands > 0) {
                person.taken += strands
                if (person.taken >= 12 && person.taken - strands < 12)
                    person.react("surprise", 0.6)
            }
            if (tool === "colour" && first && !Qt.colorEqual(person.dyedWith ?? "transparent", person.chair.colour)) {
                person.dyedWith = person.chair.colour
                person.react("delight", 0.6)
            }
        }
        function onLookChanged() { person.looks++ }
        function onRested() { person.looks++ } // when the finger lifts, the hair may still be swinging
    }

    function holds(clip: var): bool {
        // What is drawn on the hair is wider than a clip, so it also needs hair on both sides of its middle.
        const beside = clip[3] === "vanish" ? [-25, 0, 25] : [0]
        return looks >= 0 && beside.every(dx => chair.hairAt((clip[0] + dx) / 2 * size, clip[1] / 2 * size, clip[2] === "back"))
    }

    component Part: Image {
        property string file
        property real lower: 0
        readonly property string path: file ? person.folder + "/" + file + ".svg" : ""
        readonly property rect ink: path ? person.chair.inkBox(path) : Qt.rect(0, 0, 0, 0)
        readonly property real across: person.art[2] * person.size * person.pixels // the whole frame, in device pixels
        readonly property real down: person.art[3] * person.size * person.pixels
        readonly property rect cut: Qt.rect(Math.round(ink.x * across), Math.round(ink.y * down), Math.round(ink.width * across), Math.round(ink.height * down))
        x: person.art[0] + ink.x * person.art[2]; y: person.art[1] + ink.y * person.art[3] + lower
        width: ink.width * person.art[2]; height: ink.height * person.art[3]
        source: path && cut.width > 0 ? "image://part/" + [Math.round(across), Math.round(down), cut.x, cut.y, cut.width, cut.height] + "/" + path.replace("file://", "") : ""
    }
    // The four drawings of brows, eyes or mouth. All are loaded once; a change fades from one to the next.
    component Face: Item {
        id: face
        property string part
        property bool shut: false
        Repeater {
            model: person.moods
            Part {
                required property string modelData
                file: face.part + "-" + modelData
                visible: opacity > 0
                opacity: person.mood === modelData && !face.shut ? 1 : 0
                lower: person.mood === modelData ? 0 : 5
                Behavior on opacity { NumberAnimation { duration: 200 } }
                Behavior on lower { NumberAnimation { duration: 200 } }
            }
        }
    }

    component Drawing: Item {
        id: drawing
        property string part
        scale: person.size
        transformOrigin: Item.TopLeft
        readonly property var accessory: (person.about.accessories ?? []).find(a => a.part === part)
        readonly property var clip: person.about.hair.clips?.[part]
        // What is clipped to the hair goes with it, and comes back with it.
        visible: clip === undefined || person.holds(clip)

        Loader {
            active: ["brows", "mouth"].includes(drawing.part)
            sourceComponent: Face { part: drawing.part }
        }
        Loader { // the whole dark eye moves a little towards the tool
            active: drawing.part === "eyes"
            sourceComponent: Item {
                id: eyes
                readonly property bool shut: person.blinking && person.mood !== "delight"
                readonly property real dx: person.gazing ? person.gaze.x : person.chair.busy ? person.chair.at.x : 0
                readonly property real dy: person.gazing ? person.gaze.y : person.chair.busy ? person.chair.at.y : 0
                readonly property real far: Math.max(120, Math.hypot(dx, dy))
                x: dx / far * 5
                y: dy / far * 6
                Face { part: "eyes"; shut: eyes.shut }
                Part { file: "blink"; visible: eyes.shut }
            }
        }
        Loader {
            active: !["brows", "eyes", "mouth"].includes(drawing.part)
            sourceComponent: Part { file: drawing.part }
        }
    }

    Repeater {
        model: person.about.layers
        Item {
            id: slot
            required property string modelData
            Loader {
                sourceComponent: slot.modelData === "hair-back" ? back : slot.modelData === "hair-front" ? front : drawing
                Component { id: back; HairLayer { chair: person.chair; depth: 0; pixels: person.pixels } }
                Component { id: front; HairLayer { chair: person.chair; depth: 1; pixels: person.pixels } }
                Component { id: drawing; Drawing { part: slot.modelData } }
            }
        }
    }
    HairLayer { parent: person.ground; chair: person.chair; depth: 2; pixels: person.pixels }
    Repeater { // what was clipped to the hair drops to the floor, and is back on the head when the hair is
        // A part marked "vanish" is drawn on the hair, and is simply gone with it.
        model: Object.keys(person.about.hair.clips ?? {}).filter(name => person.about.hair.clips[name][3] !== "vanish")
        Item { // the Repeater's own item stays here; what is seen lies on the ground
            id: slotted
            required property string modelData
            Item {
                id: dropped
                readonly property var clip: person.about.hair.clips[slotted.modelData]
                readonly property bool gone: !person.holds(clip)
                parent: person.ground
                scale: person.size
                transformOrigin: Item.TopLeft
                visible: gone
                Part {
                    file: slotted.modelData
                    lower: dropped.gone ? (person.chair.floor - 6) / person.size - dropped.clip[1] / 2 : 0
                    Behavior on lower {
                        enabled: dropped.gone
                        NumberAnimation { duration: 600; easing.type: Easing.InQuad }
                    }
                }
            }
        }
    }
}
