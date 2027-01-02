import QtQuick

// A wish in pictures: the tool, the jar of colour, or both. A half heart says "nearly", a whole one "just right".
// Where hair was left long, "nearly" is a picture of that place instead.
// It takes no touches: the hair behind it can still be reached.
Item {
    id: bubble
    property var look
    property url folder
    property var parts: []
    property string showing // "", "wish", "nearly" or "done"
    property string kind: "wish" // stays while the bubble fades
    property string picture      // while talking, in place of the wish: "", "dots", "ear" or "heart"
    property string drawn: "dots" // stays while the bubble fades
    onPictureChanged: if (picture) drawn = picture
    readonly property bool talking: picture !== ""
    property string uneven       // as the wisher names it
    property string hint         // the picture of the place, "bubble-left"; stays while the bubble fades
    function note() {
        if (showing)
            hint = showing === "nearly" && uneven.startsWith("long-") ? uneven.replace("long", "bubble") : ""
    }
    onShowingChanged: { if (showing) kind = showing; note() }
    onUnevenChanged: note()

    width: (talking || hint ? 128 : row.width) + 40
    height: 116
    opacity: showing || talking ? 1 : 0
    visible: opacity > 0
    scale: showing || talking ? 1 : 0.7
    Behavior on opacity { NumberAnimation { duration: 220 } }
    Behavior on scale { NumberAnimation { duration: 300; easing.type: Easing.OutBack } }

    // Two round puffs lead back to the face, on the left.
    Rectangle { x: -20; y: parent.height - 30; width: 24; height: 24; radius: 12; color: "white"; border.width: 4; border.color: bubble.look.lid }
    Rectangle { x: -42; y: parent.height - 8; width: 16; height: 16; radius: 8; color: "white"; border.width: 4; border.color: bubble.look.lid }
    Rectangle { anchors.fill: parent; radius: 48; color: "white"; border.width: 5; border.color: bubble.look.lid }

    Row { // three dots: the visitor is thinking
        anchors.centerIn: parent
        visible: bubble.talking && bubble.drawn === "dots"
        spacing: 16
        Repeater {
            model: 3
            Rectangle {
                required property int index
                width: 22; height: 22; radius: 11
                color: bubble.look.lid
                SequentialAnimation on opacity {
                    running: bubble.picture === "dots"
                    loops: Animation.Infinite
                    PauseAnimation { duration: index * 160 }
                    NumberAnimation { to: 0.25; duration: 300 }
                    NumberAnimation { to: 1; duration: 300 }
                    PauseAnimation { duration: (2 - index) * 160 }
                }
            }
        }
    }
    Image {
        anchors.centerIn: parent
        visible: bubble.talking && bubble.drawn !== "dots"
        width: 80
        height: 80
        source: visible ? bubble.folder + "/" + bubble.drawn + ".svg" : ""
        sourceSize: Qt.size(160, 160)
    }

    Image {
        objectName: "bubble-hint"
        anchors.centerIn: parent
        visible: !bubble.talking && bubble.hint !== ""
        width: 100
        height: 100
        source: bubble.hint ? bubble.folder + "/" + bubble.hint + ".svg" : ""
        sourceSize: Qt.size(200, 200)
    }

    Row {
        id: row
        visible: !bubble.talking && !bubble.hint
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
