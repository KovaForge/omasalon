import QtQuick
import OmaSalon

Window {
    id: window
    required property var look        // data/looks/<name>/look.json
    required property var visitor     // data/visitors/<name>.json
    required property url lookFolder
    required property url visitorFolder
    property alias chair: chair
    property var sounds: null          // what is heard; silent without it
    property var door: null            // gives the next visitor; without it, Done does nothing
    property real pace: 1              // of the goodbye, the arrival and the wishes: the tests are in a hurry
    property alias wisher: wisher
    property var voice: null          // the visitors' own words; without it, there is no grown-ups' corner

    // A visit: "here" in the chair, then "goodbye" after Done, then "coming" for the next one.
    property string phase: "here"
    property real gone: 0              // how far the visitor is from the chair: 0 in it, 1 out of sight
    property bool mirror: false
    property bool delighted: false     // after the first look in the mirror
    readonly property int stride: Math.floor(gone * 4.99)
    onStrideChanged: if (sounds && (goodbye.running || arrival.running)) sounds.step()

    function done() {
        if (phase !== "here" || !door || chair.busy || back.running)
            return
        phase = "goodbye"
        goodbye.start()
    }
    function stay() { // Done was a mistake
        goodbye.stop()
        if (voice)
            voice.stay()
        mirror = false
        delighted = false
        phase = "here"
        again.restart()
        if (gone > 0)
            back.start()
    }
    // An eager second tap on Undo means the same thing, and must not take the last cut back as well.
    Timer { id: again; interval: 600 }
    function seatNext() {
        if (phase !== "goodbye") // Undo got in between
            return
        const next = door.next()
        if (sounds)
            sounds.hush()
        seat.active = false // nothing of the last visitor stays: not the drawings, not what lay on the floor
        visitorFolder = next.folder
        visitor = next.visitor
        delighted = false
        seat.active = true
        phase = "coming"
        arrival.start()
    }

    SequentialAnimation {
        id: goodbye
        ScriptAction { script: { window.mirror = true; if (window.voice) window.voice.look() } }
        PauseAnimation { duration: 700 * window.pace }
        ScriptAction { script: window.delighted = true }
        PauseAnimation { duration: 1100 * window.pace }
        ScriptAction { script: window.mirror = false }
        ScriptAction { script: if (window.voice) window.voice.leave() }
        NumberAnimation { target: window; property: "gone"; to: 1; duration: 1200 * window.pace; easing.type: Easing.InSine }
        ScriptAction { script: Qt.callLater(window.seatNext) }
    }
    NumberAnimation { id: back; target: window; property: "gone"; to: 0; duration: 250 * window.pace }
    SequentialAnimation {
        id: arrival
        ScriptAction { script: if (window.sounds) window.sounds.bell() }
        PauseAnimation { duration: 700 * window.pace }
        NumberAnimation { target: window; property: "gone"; to: 0; duration: 1600 * window.pace; easing.type: Easing.OutSine }
        ScriptAction { script: window.phase = "here" }
    }

    Wisher {
        id: wisher
        chair: chair
        colours: window.layout.stations.filter(s => s.do === "colour").map(s => s.colour)
        awake: window.phase === "here"
        pace: window.pace
        onFulfilled: if (seat.item) seat.item.react("delight", 1)
    }

    // The window decides, not the device: the same program runs on other computers.
    readonly property var layout: width >= height ? look.layouts.landscape : look.layouts.portrait
    readonly property real fit: Math.min(width / layout.width, height / layout.height)

    color: look.wall

    Rectangle { // the floor goes on where the window is wider than the room
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
        height: stage.y + room.floorAt * window.fit > 0 ? parent.height - stage.y - room.floorAt * window.fit : 0
        color: look.floor
    }

    Item {
        id: stage
        enabled: !grownups.open
        width: window.layout.width
        height: window.layout.height
        scale: window.fit
        transformOrigin: Item.TopLeft
        x: (window.width - width * scale) / 2
        y: (window.height - height * scale) / 2

        Image {
            id: room
            readonly property real floorAt: window.layout.floorAt
            anchors.fill: parent
            source: window.lookFolder + "/" + window.layout.room
            sourceSize: Qt.size(Math.round(width * window.fit * Screen.devicePixelRatio), Math.round(height * window.fit * Screen.devicePixelRatio))
        }

        Chair {
            id: chair
            anchors.fill: parent
            origin: Qt.point(window.layout.character[0], window.layout.character[1] + (window.visitor.sits ?? 0))
            zoom: window.layout.zoom
            character: window.visitor
            floor: (window.layout.hairAt - origin.y) / window.layout.zoom
            seated: window.phase === "here" && window.gone === 0 && !grownups.open
        }

        Loader {
            id: seat
            // Walking in and out, from the left, with a small hop at every step.
            x: chair.origin.x + window.gone * window.layout.away
            y: chair.origin.y - Math.abs(Math.sin(window.gone * 5 * Math.PI)) * 14
            scale: chair.zoom
            transformOrigin: Item.TopLeft
            opacity: Math.min(1, (1 - window.gone) * 5)
            sourceComponent: Visitor {
                chair: window.chair
                folder: window.visitorFolder
                pixels: window.fit * window.chair.zoom * Screen.devicePixelRatio
                ground: litter
                width: 1 // the mirror shows nothing of an item without a size
                height: 1
                gazing: window.phase === "goodbye"
                pleased: window.delighted
                gaze: Qt.point((window.layout.mirror[0] - chair.origin.x) / chair.zoom, (window.layout.mirror[1] - chair.origin.y) / chair.zoom)
            }
        }

        Image { // what stands in front of the chair
            anchors.fill: parent
            source: window.layout.front ? window.lookFolder + "/" + window.layout.front : ""
            sourceSize: room.sourceSize
        }

        Item { // what fell off lies in front of the table, placed as the visitor is
            id: litter
            objectName: "litter"
            x: chair.origin.x
            y: chair.origin.y
            scale: chair.zoom
            transformOrigin: Item.TopLeft
            opacity: window.phase === "goodbye" ? 1 - window.gone : 1
        }

        Item {
            anchors.fill: parent
            opacity: chair.busy ? 0.35 : 1 // the tools step aside while one is in use
            Repeater {
                model: window.layout.stations
                Station {
                    look: window.look
                    folder: window.lookFolder
                    // Gone from the tap until the next one sits: faded, it would float over whoever walks in.
                    visible: modelData.do !== "done" || window.phase === "here"
                    usable: modelData.do !== "undo" || chair.canUndo || window.phase === "goodbye"
                    aside: window.phase !== "here" && modelData.do !== "sound" && !(modelData.do === "undo" && window.phase === "goodbye")
                    icon: (modelData.do === "sound" && window.sounds && window.sounds.muted ? modelData.off : modelData.icon) ?? ""
                    chosen: window.phase === "goodbye" ? modelData.do === "undo" // the way back, if Done was a mistake
                        : modelData.do === chair.tool && (modelData.do !== "colour" || Qt.colorEqual(modelData.colour, chair.colour))
                    onTapped: {
                        if (chair.busy) // a second finger or a resting palm must not end the stroke
                            return
                        if (modelData.do === "sound") {
                            if (window.sounds)
                                window.sounds.muted = !window.sounds.muted
                        } else if (modelData.do === "undo") {
                            if (window.phase === "goodbye")
                                window.stay()
                            else if (window.phase === "here" && !again.running)
                                chair.undo()
                        } else if (window.phase !== "here") {
                            return
                        } else if (modelData.do === "done") {
                            window.done()
                        } else {
                            if (modelData.colour)
                                chair.colour = modelData.colour
                            chair.tool = modelData.do
                        }
                    }
                }
            }
        }

        Bubble {
            objectName: "bubble"
            x: window.layout.bubble[0]
            y: window.layout.bubble[1]
            look: window.look
            folder: window.lookFolder
            parts: wisher.parts
            showing: wisher.showing
        }

        Item { // the mirror comes up for the goodbye, and shows the visitor as they are now
            id: glass
            readonly property var at: window.layout.mirror
            x: at[0]
            y: at[1] + (window.mirror ? 0 : 60)
            width: at[2]
            height: at[3]
            opacity: window.mirror ? 1 : 0
            visible: opacity > 0
            Behavior on y { NumberAnimation { duration: 300 * window.pace; easing.type: Easing.OutBack } }
            Behavior on opacity { NumberAnimation { duration: 250 * window.pace } }
            Rectangle {
                anchors.fill: parent
                radius: 36
                color: "#d7eaee"
                border.width: 16
                border.color: window.look.lid
            }
            ShaderEffectSource {
                anchors.fill: parent
                anchors.margins: 16
                sourceItem: glass.visible ? seat.item : null
                // Around the face, as wide as the glass is for its height.
                sourceRect: Qt.rect(-210, -230, 420, 420 * height / Math.max(width, 1))
                textureSize: Qt.size(width * window.fit * Screen.devicePixelRatio, height * window.fit * Screen.devicePixelRatio)
                transform: Scale { origin.x: (glass.width - 32) / 2; xScale: -1 }
            }
            Repeater { // three glints
                model: [[0.86, 0.1, 34], [0.1, 0.22, 24], [0.9, 0.72, 20]]
                Text {
                    required property var modelData
                    text: "\u2726"
                    color: "white"
                    style: Text.Outline
                    styleColor: "#e0a640"
                    font.pixelSize: modelData[2]
                    x: glass.width * modelData[0] - width / 2
                    y: glass.height * modelData[1] - height / 2
                }
            }
        }
    }

    Grownups {
        id: grownups
        anchors.fill: parent
        voice: window.voice
        look: window.look
        spot: window.layout.grownups
        fit: window.fit
        corner: Qt.point(stage.x, stage.y)
    }
}
