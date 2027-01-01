import QtQuick
import OmaSalon

Window {
    id: window
    required property var look        // data/looks/<name>/look.json
    required property var visitor     // data/characters/<name>.json
    required property url lookFolder
    required property url visitorFolder
    property alias chair: chair
    property var sounds: null          // what is heard; silent without it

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
        }

        Loader { // a visitor is drawn in parts with four faces; the first character is not
            x: chair.origin.x
            y: chair.origin.y
            scale: chair.zoom
            transformOrigin: Item.TopLeft
            sourceComponent: window.visitor.layers ? drawn : first
            Component {
                id: drawn
                Visitor {
                    chair: window.chair
                    folder: window.visitorFolder
                    pixels: window.fit * window.chair.zoom * Screen.devicePixelRatio
                    ground: litter
                }
            }
            Component {
                id: first
                Character {
                    chair: window.chair
                    folder: window.visitorFolder
                    pixels: window.fit * window.chair.zoom * Screen.devicePixelRatio
                }
            }
        }

        Image { // what stands in front of the chair
            anchors.fill: parent
            source: window.layout.front ? window.lookFolder + "/" + window.layout.front : ""
            sourceSize: room.sourceSize
        }

        Item { // what fell off lies in front of the table, placed as the visitor is
            id: litter
            x: chair.origin.x
            y: chair.origin.y
            scale: chair.zoom
            transformOrigin: Item.TopLeft
        }

        Item {
            anchors.fill: parent
            opacity: chair.busy ? 0.35 : 1 // the tools step aside while one is in use
            Repeater {
                model: window.layout.stations
                Station {
                    look: window.look
                    folder: window.lookFolder
                    usable: modelData.do !== "undo" || chair.canUndo
                    icon: (modelData.do === "sound" && window.sounds && window.sounds.muted ? modelData.off : modelData.icon) ?? ""
                    chosen: modelData.do === chair.tool && (modelData.do !== "colour" || Qt.colorEqual(modelData.colour, chair.colour))
                    onTapped: {
                        if (chair.busy) // a second finger or a resting palm must not end the stroke
                            return
                        if (modelData.do === "sound") {
                            if (window.sounds)
                                window.sounds.muted = !window.sounds.muted
                        } else if (modelData.do === "undo") {
                            chair.undo()
                        } else {
                            if (modelData.colour)
                                chair.colour = modelData.colour
                            chair.tool = modelData.do
                        }
                    }
                }
            }
        }
    }
}
