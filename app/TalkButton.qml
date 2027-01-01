import QtQuick

// The button that is held or tapped to talk to the visitor. Listening is plain to see: it grows, and a ring moves
// with the loudness. Grey with a sleeping face when the day's sentences are used up.
Item {
    id: button
    objectName: "talk-button"
    property var voice: null
    property var look
    property url folder
    readonly property string mic: voice && voice.mic !== undefined ? voice.mic : ""
    readonly property bool listening: mic === "listening"
    height: width

    Rectangle { // the ring
        anchors.centerIn: parent
        visible: button.listening
        width: parent.width * (1.22 + (button.voice ? button.voice.loudness : 0) * 0.028)
        height: width
        radius: width / 2
        color: "transparent"
        border.width: button.width * 0.07
        border.color: button.look.chosen
        Behavior on width { NumberAnimation { duration: 100 } }
    }
    Rectangle {
        anchors.fill: parent
        radius: width / 2
        color: button.mic === "tired" ? "#d8d3cc" : button.look.tile
        border.width: 5
        border.color: button.listening ? button.look.chosen : button.look.lid
        opacity: button.mic === "loading" ? 0.4 : 1
        scale: button.listening ? 1.15 : 1
        Behavior on scale { NumberAnimation { duration: 120 } }
        Image {
            anchors.fill: parent
            anchors.margins: parent.width * 0.18
            source: button.folder + (button.mic === "tired" ? "/sleep.svg" : "/mic.svg")
            sourceSize: Qt.size(256, 256)
        }
    }
    TapHandler {
        gesturePolicy: TapHandler.ReleaseWithinBounds
        onPressedChanged: {
            if (!button.voice)
                return
            if (pressed)
                button.voice.press()
            else
                button.voice.release()
        }
    }
}
