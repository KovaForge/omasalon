import QtQuick
import QtQuick3D
import OmaSalon

// The salon in three dimensions, in the space of docs/CORE_API.md, from the models of data/models. The camera
// stands where the chair says, so that a point on the plane through the middle of the head lies under the same
// point of the window. The room is a view of its own below: nothing in it moves, so it is drawn only when the
// window changes.
Item {
    id: view
    property Chair chair
    property bool light: false // no edge smoothing and no moving shadows
    property url folder        // data/visitors/<name>, beside whose parent data/models lies
    property real away: 0      // how far the visitor stands to the side of the chair, in stage points
    property real hop: 0       // and how high, in the middle of a step
    property bool happy: false
    property bool listening: false // leaning in, to hear better
    property real lean: listening ? 9 : 0 // degrees
    Behavior on lean { NumberAnimation { duration: 220; easing.type: Easing.OutQuad } }
    property real bow: 0
    function nod() { nodding.restart() }
    SequentialAnimation {
        id: nodding
        NumberAnimation { target: view; property: "bow"; to: 8; duration: 170; easing.type: Easing.InOutSine }
        NumberAnimation { target: view; property: "bow"; to: 0; duration: 230; easing.type: Easing.InOutSine }
    }
    property point gaze        // where the eyes go, in stage points from the face; else to the tool
    property bool gazing: false
    property var jars: []      // the stations with a colour: where the jars stand, in the points of the chair

    readonly property var about: chair.character
    readonly property url models: folder.toString().replace(/\/visitors\/([^\/]*)$/, "/models/$1")
    readonly property url salonModels: folder.toString().replace(/\/visitors\/[^\/]*$/, "/models/salon")
    readonly property var salon: Models.parts(salonModels)
    readonly property real lookX: gazing ? gaze.x : chair.busy ? chair.at.x : 0
    readonly property real lookY: gazing ? gaze.y : chair.busy ? chair.at.y : 0

    // Smile or calm for a while, and now and then a short reaction on top.
    property bool resting: true
    property string reaction: ""
    readonly property string mood: hold ? (hold === "blink" ? "calm" : hold) : happy ? "delight" : gazing ? "smile" : reaction || (resting ? "smile" : "calm")
    property bool blinking: false
    property string hold: ""  // for the picture test: one face that stays, "blink" too
    readonly property bool shut: hold ? hold === "blink" : blinking && mood !== "delight"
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
            view.resting = Math.random() < (view.about.smiles ?? 0.5)
            interval = 4000 + Math.random() * 8000
        }
    }
    Timer { id: after; interval: 1400; onTriggered: view.reaction = "" }
    Timer {
        running: Qt.application.state === Qt.ApplicationActive
        repeat: true
        interval: 3500
        onRunningChanged: view.blinking = false
        onTriggered: {
            view.blinking = !view.blinking
            interval = view.blinking ? 130 : 2500 + Math.random() * 3500
        }
    }
    Connections {
        target: view.chair
        function onUsed(tool, first, strands, moved) {
            if (first)
                view.taken = 0
            if (tool === "cut" && strands > 0) {
                view.taken += strands
                if (view.taken >= 12 && view.taken - strands < 12)
                    view.react("surprise", 0.6)
            }
            if (tool === "colour" && first && !Qt.colorEqual(view.dyedWith ?? "transparent", view.chair.colour)) {
                view.dyedWith = view.chair.colour
                view.react("delight", 0.6)
            }
        }
        function onLookChanged() { view.looks++ }
        function onRested() { view.looks++ } // when the finger lifts, the hair may still be swinging
    }

    component Lens: PerspectiveCamera {
        position: view.chair.eye
        fieldOfView: view.chair.fov
        fieldOfViewOrientation: PerspectiveCamera.Vertical
        clipNear: 100
        clipFar: 20000
    }
    component Air: SceneEnvironment {
        backgroundMode: SceneEnvironment.Transparent
        antialiasingMode: view.light ? SceneEnvironment.NoAA : SceneEnvironment.MSAA
        antialiasingQuality: SceneEnvironment.Medium
    }
    component Daylight: Node {
        property bool shadows: false
        DirectionalLight {
            castsShadow: parent.shadows
            shadowFactor: 30
            shadowMapQuality: Light.ShadowMapQualityHigh
            softShadowQuality: Light.PCF16
            shadowMapFar: 6000
            shadowBias: 12
            pcfFactor: 6
            eulerRotation: Qt.vector3d(-38, 28, 0)
            brightness: 0.75
            // The fill of the room: the key is never more than about twice as much, see docs/design/3d.
            ambientColor: Qt.rgba(0.55, 0.51, 0.48, 1)
        }
        DirectionalLight {
            eulerRotation: Qt.vector3d(-10, -120, 0)
            brightness: 0.2
        }
        DirectionalLight { // what the floor and the cloth throw back up, under chins and brims
            eulerRotation: Qt.vector3d(40, -10, 0)
            brightness: 0.3
            color: "#ffe6cf"
        }
    }
    component Form: MorphTarget {
        property real much
        Behavior on much { NumberAnimation { duration: 180 } }
        weight: much
        attributes: MorphTarget.Position
    }
    // One sculpted part. `forms` says how much of each of its other forms shows, by their names.
    component Part: Model {
        id: model
        property var about
        property var forms: ({})
        // Grain on the big surfaces and the clothes. The floor picture holds eight boards, one to each plank of the floor.
        readonly property var grain: ({
            "room-floor": {"map": "grain-floor.jpg", "tile": Qt.vector3d(592, 592, 1010 / 592 + 33 / 512), "lying": true},
            "room-wall": {"map": "grain-plaster.jpg", "tile": Qt.vector3d(420, 420, 0), "lying": false},
            "room-skirting": {"map": "grain-oak.jpg", "tile": Qt.vector3d(300, 300, 0), "lying": false},
            "room-window": {"map": "grain-oak.jpg", "tile": Qt.vector3d(300, 300, 0), "lying": false},
            "room-shelf": {"map": "grain-oak.jpg", "tile": Qt.vector3d(300, 300, 0), "lying": false},
            "body": {"map": "grain-linen.jpg", "tile": Qt.vector3d(150, 150, 0), "lying": false}
        })[about.name]
        Texture {
            id: picture
            source: model.grain ? view.salonModels + "/" + model.grain.map : ""
            generateMipmaps: true
            mipFilter: Texture.Linear
        }
        geometry: Shape {
            id: shape
            source: model.about.file
            tile: model.grain?.tile ?? Qt.vector3d(0, 0, 0)
            lying: model.grain?.lying ?? false
        }
        materials: PrincipledMaterial {
            baseColor: model.about.colour
            roughness: model.about.roughness
            metalness: model.about.metalness
            opacity: model.about.opacity
            vertexColorsEnabled: true
            baseColorMap: model.grain ? picture : null
        }
        morphTargets: shape.targets.length === 0 ? [] : [first, second, third, fourth].slice(0, shape.targets.length)
        Form { id: first; much: model.forms[shape.targets[0]] ?? 0 }
        Form { id: second; much: model.forms[shape.targets[1]] ?? 0 }
        Form { id: third; much: model.forms[shape.targets[2]] ?? 0 }
        Form { id: fourth; much: model.forms[shape.targets[3]] ?? 0 }
    }

    View3D { // the room
        anchors.fill: parent
        environment: Air {}
        camera: Lens {}
        Daylight {}
        // The shapes of the soft shadows on the wall.
        Blur { id: shelfShadow; wide: 280; high: 18; blur: 15; strength: 0.32 }
        Blur { id: jarShadow; wide: 54; high: 66 }
        Blur { id: towelShadow; wide: 118; high: 56 }
        Blur { id: bottleShadow; wide: 28; high: 52 }
        Repeater3D {
            model: view.salon.filter(p => p.group === "room" && p.name !== "room-shelf" && p.name !== "room-things")
            Part { required property var modelData; about: modelData }
        }
        // The shelf with the towels and bottles hangs where no jar is in front of it.
        Repeater3D {
            model: view.salon.filter(p => p.name === "room-shelf")
            Shelf {
                required property var modelData
                shelf: modelData
                stocked: true
                at: view.tall ? Qt.point(688, 655) : Qt.point(828, 428)
                size: view.tall ? 0.62 : 0.86
            }
        }
        Model { // one soft round shadow under the chair, which does not move
            source: "#Rectangle"
            position: Qt.vector3d(0, -428, -30)
            eulerRotation.x: -90
            scale: Qt.vector3d(5.6, 3.8, 1)
            materials: PrincipledMaterial {
                lighting: PrincipledMaterial.NoLighting
                alphaMode: PrincipledMaterial.Blend
                baseColorMap: Texture {
                    sourceItem: Canvas {
                        width: 128
                        height: 128
                        onPaint: {
                            const c = getContext("2d")
                            const soft = c.createRadialGradient(64, 64, 10, 64, 64, 64)
                            soft.addColorStop(0, "#66301c10")
                            soft.addColorStop(1, "#00301c10")
                            c.fillStyle = soft
                            c.fillRect(0, 0, 128, 128)
                        }
                    }
                }
            }
        }
        // Each row of jars stands on a board on the wall, each jar over its place to tap.
        Repeater3D {
            model: view.salon.filter(p => p.name === "room-shelf")
            Node {
                id: boards
                required property var modelData
                Repeater3D {
                    model: view.rows
                    Shelf {
                        required property var modelData
                        shelf: boards.modelData
                        at: Qt.point((modelData.left + modelData.right) / 2, modelData.top + modelData.size + 2)
                        size: (modelData.right - modelData.left + 22) / 280 / view.chair.zoom // 280: the board's width
                        thick: 0.6
                    }
                }
            }
        }
        Repeater3D {
            model: view.jars
            Node {
                id: jar
                required property var modelData
                readonly property bool chosen: view.chair.tool === "colour" && Qt.colorEqual(modelData.colour, view.chair.colour)
                readonly property real far: modelData.size * (chosen ? 1.12 : 1) / 74 / view.chair.zoom // 74: a jar's height
                                            * view.depth(view.wall)
                position: view.onPlane(modelData.x + modelData.size / 2, modelData.y + modelData.size + (chosen ? -6 : 2), view.wall)
                scale: Qt.vector3d(far, far, far)
                Soft { // its shadow on the wall, down and to the right
                    picture: jarShadow
                    position: Qt.vector3d(9, 26, -34 / jar.far)
                }
                Repeater3D {
                    model: view.salon.filter(p => p.group === "jar")
                    Part {
                        required property var modelData
                        about: modelData.name === "jar-paint" ? Object.assign({}, modelData, {"colour": jar.modelData.colour}) : modelData
                    }
                }
            }
        }
    }

    readonly property bool tall: height > width
    readonly property real wall: -415 // where the shelves hang: the middle of the sculpted board

    // The jars that stand side by side share a board.
    readonly property var rows: {
        const out = []
        for (const j of jars) {
            const row = out.find(r => r.top === j.y && j.x - r.right < j.size)
            if (row)
                row.right = j.x + j.size
            else
                out.push({"top": j.y, "left": j.x, "right": j.x + j.size, "size": j.size})
        }
        return out
    }

    // The sculpted shelf, with the middle of its top face under a point of the window.
    component Shelf: Node {
        id: board
        property var shelf
        property point at
        property real size: 1
        property real thick: size
        property bool stocked: false // with the towels and bottles on it
        readonly property real far: view.depth(view.wall)
        readonly property real back: -34 / (size * far) // just in front of the wall
        position: view.onPlane(at.x, at.y, view.wall)
        scale: Qt.vector3d(size * far, thick * far, size * far)
        // Soft shadows on the wall, down and to the right, away from the window.
        Soft { picture: shelfShadow; position: Qt.vector3d(9, -24, board.back) }
        Soft { visible: board.stocked; picture: towelShadow; position: Qt.vector3d(-65, 18, board.back) }
        Repeater3D {
            model: board.stocked ? [[30, 62], [70, 46], [110, 54]] : [] // the bottles: where and how tall
            Soft {
                required property var modelData
                picture: bottleShadow
                tall: modelData[1] / bottleShadow.high
                position: Qt.vector3d(modelData[0] + 9, modelData[1] / 2 - 10, board.back)
            }
        }
        Part { // in its file the board's top is at this point
            position: Qt.vector3d(-430, -198, 415)
            about: board.shelf
        }
        Repeater3D {
            model: board.stocked ? view.salon.filter(p => p.name === "room-things") : []
            Part {
                required property var modelData
                position: Qt.vector3d(-430, -198, 415)
                about: modelData
            }
        }
    }

    // A blurred box, drawn once: the shape of a soft shadow.
    component Blur: Texture {
        id: blurred
        property real wide
        property real high
        property real blur: 12
        property real strength: 0.22
        sourceItem: Canvas {
            width: blurred.wide + 2 * blurred.blur
            height: blurred.high + 2 * blurred.blur
            onPaint: {
                const c = getContext("2d"), steps = 8
                c.clearRect(0, 0, width, height)
                for (let i = 0; i < steps; i++) { // each step one share darker than the one around it
                    const in_ = 2 * blurred.blur * i / steps
                    c.fillStyle = Qt.rgba(0.19, 0.11, 0.06, 1 / (steps - i))
                    c.beginPath()
                    c.roundedRect(in_, in_, width - 2 * in_, height - 2 * in_, blurred.blur, blurred.blur)
                    c.fill()
                }
            }
        }
    }
    component Soft: Model {
        property Blur picture
        property real tall: 1
        source: "#Rectangle"
        scale: Qt.vector3d((picture.wide + 2 * picture.blur) / 100, (picture.high * tall + 2 * picture.blur) / 100, 1)
        opacity: picture.strength
        materials: PrincipledMaterial {
            lighting: PrincipledMaterial.NoLighting
            alphaMode: PrincipledMaterial.Blend
            baseColorMap: picture
        }
    }
    // How much bigger a thing at the depth z has to be to look as big as on the plane through the head.
    function depth(z: real): real { return (chair.eye.z - z) / chair.eye.z }

    // A point of the window at the depth z of the salon.
    function onPlane(x: real, y: real, z: real): vector3d {
        const eye = chair.eye, k = depth(z)
        const px = (x - chair.origin.x) / chair.zoom, py = (chair.origin.y - y) / chair.zoom
        return Qt.vector3d(eye.x + (px - eye.x) * k, eye.y + (py - eye.y) * k, z)
    }

    View3D {
        anchors.fill: parent
        environment: Air {}
        camera: Lens {}
        Daylight { shadows: !view.light }

        Node { // the chair turns with whoever sits in it
            eulerRotation.y: view.chair.yaw
            Repeater3D {
                model: view.salon.filter(p => p.group === "turn")
                Part { required property var modelData; about: modelData }
            }
        }

        // The tool in hand, where the finger is, a little in front of the head.
        Node {
            id: hand
            readonly property string name: view.chair.tool === "colour" ? "jar" : "tool-" + view.chair.tool
            readonly property real near: 170
            visible: view.chair.busy
            position: view.onPlane(view.chair.origin.x + view.chair.at.x * view.chair.zoom,
                                   view.chair.origin.y + view.chair.at.y * view.chair.zoom, near)
            Repeater3D {
                model: view.salon.filter(p => hand.name === "jar" ? p.group === "jar" : p.name === hand.name)
                Part {
                    required property var modelData
                    about: modelData.name === "jar-paint" ? Object.assign({}, modelData, {"colour": view.chair.colour.toString()}) : modelData
                    // A jar is tipped over the hair; the other tools are shaped to be held as they are.
                    eulerRotation.z: hand.name === "jar" ? 125 : 0
                }
            }
        }

        Node {
            objectName: "visitor"
            x: view.away
            y: view.hop
            eulerRotation: Qt.vector3d(view.lean + view.bow, view.chair.yaw, 0)

            Repeater3D {
                model: Models.parts(view.models)
                Node {
                    id: slot
                    required property var modelData
                    readonly property string name: modelData.name
                    readonly property bool eye: name.startsWith("eye-")
                    readonly property var pivot: Qt.vector3d(modelData.pivot[0], modelData.pivot[1], modelData.pivot[2])
                    // What is clipped to the hair drops to the floor when the hair is cut away, and is back with it.
                    readonly property var clip: view.about.hair?.clips?.[name]
                    readonly property bool gone: clip !== undefined && view.looks >= 0
                                                 && !view.chair.hairAt(clip[0], clip[1], clip[2])
                    property real fallen: gone ? -view.chair.floor - clip[1] + 8 : 0 // the floor is in head units, as the clip is
                    Behavior on fallen {
                        enabled: slot.gone
                        NumberAnimation { duration: 600; easing.type: Easing.InQuad }
                    }
                    visible: !(gone && clip[3] === "vanish")
                    // On the floor it stays where it is when the visitor, who then faces the front, walks out.
                    readonly property bool dropped: gone && clip[3] !== "vanish"
                    position: Qt.vector3d(pivot.x - (dropped ? view.away : 0),
                                          pivot.y + (clip && clip[3] !== "vanish" ? fallen : 0) - (dropped ? view.hop : 0), pivot.z)
                    // The eyes turn a little towards the tool.
                    eulerRotation: eye ? Qt.vector3d(Math.max(-14, Math.min(14, view.lookY / 14)),
                                                     Math.max(-18, Math.min(18, view.lookX / 14)), 0)
                                       : Qt.vector3d(0, 0, 0)
                    Part {
                        position: Qt.vector3d(-slot.pivot.x, -slot.pivot.y, -slot.pivot.z)
                        about: slot.modelData
                        forms: ({"smile": view.mood === "smile" ? 1 : 0, "surprise": view.mood === "surprise" ? 1 : 0,
                                 "delight": view.mood === "delight" ? 1 : 0,
                                 "blink": view.shut ? 1 : 0})
                    }
                }
            }

            Model {
                geometry: Hair { chair: view.chair; light: view.light }
                materials: hairMaterial
            }
        }

        Model { // the cut hair stays on the floor when the visitor walks out
            objectName: "cut-hair"
            eulerRotation.y: view.chair.yaw
            geometry: Hair { chair: view.chair; pieces: true }
            materials: hairMaterial
        }

        CustomMaterial {
            id: hairMaterial
            shadingMode: CustomMaterial.Unshaded
            cullMode: Material.NoCulling
            vertexShader: "hair.vert"
            fragmentShader: "hair.frag"
        }
    }
}
