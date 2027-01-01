import QtQuick
import QtQuick3D
import OmaSalon

// The visitor in the chair, in three dimensions and in the space of docs/CORE_API.md. The camera stands where the
// chair says, so that a point on the plane through the middle of the head lies under the same point of the window.
//
// Head, body and face are stand-in shapes until the models of data/models are loaded.
View3D {
    id: view
    property Chair chair
    property real away: 0      // how far the visitor stands to the side of the chair, in stage points
    property bool happy: false
    property point gaze        // where the eyes go, in stage points from the face; else to the tool
    property bool gazing: false

    readonly property var about: chair.character
    readonly property var bodies: about.bodies ?? about.hair?.bodies
    readonly property color skin: about.skin ?? "#e0ab7e"
    property bool blinking: false
    readonly property real lookX: gazing ? gaze.x : chair.busy ? chair.at.x : 0
    readonly property real lookY: gazing ? gaze.y : chair.busy ? chair.at.y : 0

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

    environment: SceneEnvironment {
        backgroundMode: SceneEnvironment.Transparent
        antialiasingMode: SceneEnvironment.MSAA
        antialiasingQuality: SceneEnvironment.Medium
    }
    camera: PerspectiveCamera {
        position: view.chair.eye
        fieldOfView: view.chair.fov
        fieldOfViewOrientation: PerspectiveCamera.Vertical
        clipNear: 100
        clipFar: 20000
    }
    DirectionalLight {
        eulerRotation: Qt.vector3d(-38, 28, 0)
        brightness: 0.85
        ambientColor: Qt.rgba(0.42, 0.39, 0.37, 1)
    }
    DirectionalLight {
        eulerRotation: Qt.vector3d(-10, -120, 0)
        brightness: 0.25
    }

    component Skin: PrincipledMaterial {
        baseColor: view.skin
        roughness: 0.75
    }
    component Cloth: PrincipledMaterial {
        baseColor: "#7f9c8a"
        roughness: 0.95
    }
    // A round shape given by its middle and three half widths; Qt's sphere is 100 across.
    component Round: Model {
        property var body
        source: "#Sphere"
        position: body ? Qt.vector3d(body.at[0], body.at[1], body.at[2]) : Qt.vector3d(0, 0, 0)
        scale: body ? Qt.vector3d(body.radii[0] / 50, body.radii[1] / 50, body.radii[2] / 50) : Qt.vector3d(0, 0, 0)
    }

    Node {
        x: view.away
        eulerRotation.y: view.chair.yaw

        Node {
            id: face
            readonly property var head: view.bodies?.head ?? {"at": [0, 0, 0], "radii": [100, 105, 97]}
            readonly property real rx: head.radii[0]
            readonly property real ry: head.radii[1]
            readonly property real rz: head.radii[2]
            // A place on the front of the head, in parts of its half widths.
            function on(x: real, y: real): vector3d {
                return Qt.vector3d(x * rx, y * ry, rz * Math.sqrt(Math.max(1 - x * x - y * y, 0)))
            }
            Round { body: face.head; materials: Skin {} }
            Repeater3D {
                model: [-1, 1]
                Node {
                    required property int modelData
                    position: face.on(modelData * 0.38, -0.04)
                    Model { // the white
                        source: "#Sphere"
                        scale: Qt.vector3d(0.22, view.blinking ? 0.02 : 0.2, 0.08)
                        materials: PrincipledMaterial { baseColor: "#f7f3ee"; roughness: 0.4 }
                    }
                    Model { // the dark of the eye, which follows the tool
                        source: "#Sphere"
                        visible: !view.blinking
                        position: Qt.vector3d(Math.max(-4, Math.min(4, view.lookX / 30)), Math.max(-4, Math.min(4, -view.lookY / 30)), 4)
                        scale: Qt.vector3d(0.11, 0.12, 0.04)
                        materials: PrincipledMaterial { baseColor: "#2a1b14"; roughness: 0.15 }
                    }
                    Model { // brow
                        source: "#Sphere"
                        y: view.happy ? 24 : 21
                        scale: Qt.vector3d(0.24, 0.04, 0.05)
                        materials: PrincipledMaterial { baseColor: view.about.hairColour ?? "#3a2a20"; roughness: 0.9 }
                    }
                }
            }
            Model { // nose
                source: "#Sphere"
                position: face.on(0, -0.22)
                scale: Qt.vector3d(0.17, 0.15, 0.14)
                materials: Skin {}
            }
            Model { // mouth
                source: "#Sphere"
                position: face.on(0, -0.47)
                scale: Qt.vector3d(view.happy ? 0.42 : 0.3, view.happy ? 0.12 : 0.055, 0.07)
                materials: PrincipledMaterial { baseColor: "#a9524d"; roughness: 0.6 }
            }
            Repeater3D { // ears
                model: [-1, 1]
                Model {
                    required property int modelData
                    source: "#Sphere"
                    position: Qt.vector3d(modelData * face.rx * 0.99, -0.08 * face.ry, -6)
                    scale: Qt.vector3d(0.16, 0.36, 0.22)
                    materials: Skin {}
                }
            }
        }
        Round { body: view.bodies?.neck; materials: Skin {} }
        Round { body: view.bodies?.shoulders; materials: Cloth {} }
        Round { // the rest of the body, down into the chair
            body: view.bodies ? {"at": [0, view.bodies.shoulders.at[1] - 95, -25], "radii": [125, 140, 85]} : null
            materials: Cloth {}
        }

        Model {
            geometry: Hair { chair: view.chair }
            materials: hairMaterial
        }
        Model {
            geometry: Hair { chair: view.chair; pieces: true }
            materials: hairMaterial
        }
    }

    CustomMaterial {
        id: hairMaterial
        shadingMode: CustomMaterial.Unshaded
        cullMode: Material.NoCulling
        vertexShader: "hair.vert"
        fragmentShader: "hair.frag"
    }
}
