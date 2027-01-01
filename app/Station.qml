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
    Rectangle {
        visible: modelData.colour !== undefined
        anchors.fill: parent
        anchors.topMargin: 6
        color: modelData.colour ?? "transparent"
        border.width: station.chosen ? 5 : 0
        border.color: look.tile
        Rectangle { x: -2; y: -6; width: parent.width + 4; height: 12; color: look.lid }
        Rectangle { x: 8; y: 15; width: 6; height: parent.height - 24; color: "#66ffffff" }
    }
    TapHandler {
        gesturePolicy: TapHandler.ReleaseWithinBounds
        onTapped: station.tapped()
    }
}
