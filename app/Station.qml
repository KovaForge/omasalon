import QtQuick

// One thing to tap: a tool on its tile, or a jar of colour. Everything about it comes from the look's data file.
Item {
    id: station
    required property var modelData
    property var look
    property url folder
    property bool chosen: false
    property bool usable: true
    property bool aside: false // out of the way while a visitor leaves or arrives
    property string icon
    signal tapped

    x: modelData.x
    y: modelData.y
    width: modelData.size
    height: modelData.size
    opacity: aside ? (modelData.colour ? 0 : 0.25) : usable ? 1 : 0.45
    Behavior on opacity { NumberAnimation { duration: 250 } }

    Rectangle {
        visible: modelData.icon !== undefined
        anchors.fill: parent
        color: look.tile
        border.width: station.chosen ? 5 : 0
        border.color: look.chosen
        Image {
            anchors.fill: parent
            source: station.icon ? station.folder + "/" + station.icon : ""
            sourceSize: Qt.size(width * 2, height * 2)
        }
    }
    Rectangle { // round the chosen jar, which itself stands behind, in the 3D salon
        visible: modelData.colour !== undefined && station.chosen
        anchors.fill: parent
        anchors.margins: -5
        radius: 14
        color: "transparent"
        border.width: 5
        border.color: look.tile
    }
    TapHandler {
        gesturePolicy: TapHandler.ReleaseWithinBounds
        onTapped: station.tapped()
    }
}
