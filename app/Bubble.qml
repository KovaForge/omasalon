import QtQuick

// A wish in pictures: the tool, the jar of colour, or both. A half heart says "nearly", a whole one "just right".
// It takes no touches: the hair behind it can still be reached.
Item {
    id: bubble
    property var look
    property url folder
    property var parts: []
    property string showing // "", "wish", "nearly" or "done"
    property string kind: "wish" // stays while the bubble fades
    onShowingChanged: if (showing) kind = showing

    width: row.width + 40
    height: 116
    opacity: showing ? 1 : 0
    visible: opacity > 0
    scale: showing ? 1 : 0.7
    Behavior on opacity { NumberAnimation { duration: 220 } }
    Behavior on scale { NumberAnimation { duration: 300; easing.type: Easing.OutBack } }

    // Two round puffs lead back to the face, on the left.
    Rectangle { x: -20; y: parent.height - 30; width: 24; height: 24; radius: 12; color: "white"; border.width: 4; border.color: bubble.look.lid }
    Rectangle { x: -42; y: parent.height - 8; width: 16; height: 16; radius: 8; color: "white"; border.width: 4; border.color: bubble.look.lid }
    Rectangle { anchors.fill: parent; radius: 48; color: "white"; border.width: 5; border.color: bubble.look.lid }

    Row {
        id: row
        anchors.centerIn: parent
        spacing: 10
        Repeater {
            model: bubble.parts
            Item {
                id: picture
                required property var modelData
                width: 80
                height: 80
                Image {
                    anchors.fill: parent
                    source: picture.modelData.icon ? bubble.folder + "/" + picture.modelData.icon : ""
                    sourceSize: Qt.size(160, 160)
                }
                Item { // a jar, as on the shelf
                    visible: picture.modelData.colour !== undefined
                    anchors.fill: parent
                    anchors.margins: 6
                    Rectangle { anchors.fill: parent; anchors.topMargin: 6; color: picture.modelData.colour ?? "transparent" }
                    Rectangle { x: -2; width: parent.width + 4; height: 12; color: bubble.look.lid }
                    Rectangle { x: 8; y: 20; width: 6; height: parent.height - 28; color: "#66ffffff" }
                }
            }
        }
        Image {
            visible: bubble.kind !== "wish"
            width: visible ? 72 : 0
            height: 72
            anchors.verticalCenter: parent.verticalCenter
            source: visible ? bubble.folder + (bubble.kind === "done" ? "/heart.svg" : "/heart-half.svg") : ""
            sourceSize: Qt.size(144, 144)
        }
    }
}
