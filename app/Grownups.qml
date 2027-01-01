import QtQuick
import OmaSalon

// The grown-ups' corner: a small button that has to be held, then three numbers written as words, which a child
// who cannot read does not get past. Behind it: what the voice is, its key and its daily limit.
Item {
    id: area
    property var voice: null
    property var look
    property var spot: [0, 0, 64]      // where the button sits, in stage points of the window's layout
    property real fit: 1
    property point corner              // of the stage in the window
    property int need: 3000            // milliseconds of holding; the tests are in a hurry
    property string page: ""           // "", "ask" or "panel"
    readonly property bool open: page !== ""
    property var code: []
    property int typed: 0
    readonly property var words: ["zero", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine"]

    function ask() {
        code = [0, 1, 2].map(() => Math.floor(Math.random() * 10))
        typed = 0
        page = "ask"
    }
    function press(digit) {
        if (digit !== code[typed])
            page = ""
        else if (++typed === code.length)
            page = "panel"
    }
    function close() { page = "" }
    onOpenChanged: if (!open) camera.scanning = false
    // The camera is not left on: not behind another window, and not for longer than a scan takes.
    Connections {
        target: Qt.application
        function onStateChanged() { if (Qt.application.state !== Qt.ApplicationActive) camera.scanning = false }
    }
    Timer { running: camera.scanning; interval: 60000; onTriggered: camera.scanning = false }

    // A short press says what is wanted, and a ring fills round the button for as long as it is held.
    property real progress: 0 // of the holding, 0 to 1
    NumberAnimation { id: filling; target: area; property: "progress"; from: 0; to: 1; duration: area.need }
    Timer { id: held; interval: area.need; onTriggered: { area.release(); hint.stop(); area.ask() } }
    Timer { id: hint; interval: 2000 }
    function release() {
        held.stop()
        filling.stop()
        progress = 0
    }

    Rectangle {
        id: cog
        objectName: "grownups-button"
        visible: area.voice !== null && !area.open
        x: area.corner.x + area.spot[0] * area.fit
        y: area.corner.y + area.spot[1] * area.fit
        width: area.spot[2] * area.fit
        height: width
        radius: width / 2
        color: area.look.tile
        border.width: 3
        border.color: area.look.lid
        opacity: hold.pressed ? 1 : 0.6
        scale: hold.pressed ? 1.25 : 1
        Behavior on scale { NumberAnimation { duration: 150 } }
        Text { anchors.centerIn: parent; text: "\u2699"; font.pixelSize: parent.width * 0.6; color: area.look.lid }
        Canvas { // the ring
            anchors.fill: parent
            anchors.margins: -parent.width * 0.14
            visible: area.progress > 0
            readonly property real done: area.progress
            onDoneChanged: requestPaint()
            onPaint: {
                const c = getContext("2d")
                c.reset()
                c.lineWidth = width * 0.09
                c.strokeStyle = area.look.chosen
                c.arc(width / 2, height / 2, (width - c.lineWidth) / 2, -Math.PI / 2, -Math.PI / 2 + done * 2 * Math.PI)
                c.stroke()
            }
        }
        MouseArea {
            id: hold
            anchors.fill: parent
            preventStealing: true // a finger that wobbles goes on holding
            onPressed: {
                held.restart()
                filling.restart()
                hint.restart()
            }
            onReleased: area.release()
            onCanceled: area.release()
        }
    }
    Rectangle {
        objectName: "grownups-hint"
        visible: cog.visible && (hold.pressed || hint.running)
        // Beside the button, on the side that has room.
        x: cog.x < area.width / 2 ? cog.x + cog.width * 1.3 : cog.x - width - cog.width * 0.3
        anchors.verticalCenter: cog.verticalCenter
        width: says.implicitWidth + 28
        height: says.implicitHeight + 16
        radius: 14
        color: area.look.tile
        border.width: 3
        border.color: area.look.lid
        Text {
            id: says
            anchors.centerIn: parent
            text: "Hold for " + Math.round(area.need / 1000) + " seconds"
            font.pixelSize: Math.max(18, 22 * area.fit)
            color: "#2a1d14"
        }
    }

    component Button: Rectangle {
        id: button
        property alias text: label.text
        signal tapped
        width: Math.max(label.implicitWidth + 44, 80)
        height: 68
        radius: 16
        color: area.look.tile
        border.width: 3
        border.color: area.look.lid
        Text { id: label; anchors.centerIn: parent; font.pixelSize: 24; color: "#2a1d14" }
        TapHandler { gesturePolicy: TapHandler.ReleaseWithinBounds; onTapped: button.tapped() }
    }
    component Line: Text {
        width: parent.width
        wrapMode: Text.WordWrap
        font.pixelSize: 21
        color: "#2a1d14"
    }

    Rectangle {
        anchors.fill: parent
        visible: area.open
        color: area.look.wall
        MouseArea { anchors.fill: parent } // nothing behind it is touched

        Column {
            visible: area.page === "ask"
            anchors.centerIn: parent
            spacing: 24
            Text {
                objectName: "code"
                anchors.horizontalCenter: parent.horizontalCenter
                font.pixelSize: 30
                color: "#2a1d14"
                text: "Grown-ups: tap " + area.code.map(d => area.words[d]).join(", ")
            }
            Grid {
                anchors.horizontalCenter: parent.horizontalCenter
                columns: 5
                spacing: 14
                Repeater {
                    model: 10
                    Button {
                        required property int index
                        text: index
                        onTapped: area.press(index)
                    }
                }
            }
            Button { anchors.horizontalCenter: parent.horizontalCenter; text: "Back"; onTapped: area.close() }
        }

        Column {
            objectName: "grownups-panel"
            visible: area.page === "panel"
            anchors.centerIn: parent
            width: Math.min(parent.width - 64, 760)
            spacing: talkRow.visible ? 8 : 14
            Line { text: "For grown-ups: the visitors' voices"; font.pixelSize: 30; font.bold: true }
            // While the camera is on, its picture needs the room: Close has to stay in the window.
            Line { visible: !camera.scanning; text: "With a MiniMax key, visitors speak with voices made by AI. The game then sends to MiniMax (api.minimax.io): the game's visitor (name, sex, age group, character), the moment of the visit, the wish and how far it has come, what was done to the hair, the salon's colours, the visitor's last sentences, and the sentence to be spoken. It also says that the player is a child." }
            Line { visible: !camera.scanning && !(area.voice && area.voice.talking); text: "Nothing else about your child is sent: no name, no microphone and no picture." }
            Line { visible: !camera.scanning; text: "The camera is on only while you scan the key, and no picture is kept. Each new sentence costs a little on your MiniMax account, up to the daily number below. Without a key the game works as before." }
            Line { visible: talkRow.visible; text: "When talking is on, you or your child can hold the microphone button and talk to the visitor. The iPad turns the speech into text by itself; no sound is stored or sent. Names, places, ages and phone numbers are taken out, but this can miss some: please ask your child not to say private things. The text goes to MiniMax, which writes the answer. It stores the text in the United States, may use it to improve its service, and says that nobody under 16 may give it personal information. Each answer counts as one sentence." }
            Row {
                id: talkRow
                spacing: 14
                visible: !camera.scanning && !!area.voice && area.voice.earHere && area.voice.key
                Line { width: implicitWidth; anchors.verticalCenter: parent.verticalCenter; text: "Talking with visitors: " + (area.voice && area.voice.talking ? "on" : "off") }
                Button { objectName: "talk-switch"; text: area.voice && area.voice.talking ? "Turn off" : "Turn on"; onTapped: area.voice.setTalking(!area.voice.talking) }
            }
            Line {
                font.bold: true
                text: !area.voice ? "" : area.voice.key ? "Voices are on. Sentences paid for today: " + area.voice.used + " of " + area.voice.limit + "."
                    : "Voices are off: there is no key."
            }
            Scanner {
                id: camera
                visible: scanning
                width: parent.width
                height: visible ? Math.min(parent.width * 0.45, 300) : 0
                onFound: key => area.voice.saveKey(key)
            }
            Line { visible: camera.scanning; text: camera.trouble || "Show the camera a QR code that holds your key." }
            Row {
                spacing: 14
                Button { text: camera.scanning ? "Stop the camera" : "Scan the key"; onTapped: camera.scanning = !camera.scanning }
                Button { visible: area.voice !== null && area.voice.key; text: "Remove the key"; onTapped: area.voice.removeKey() }
            }
            Row {
                spacing: 14
                Line { width: implicitWidth; anchors.verticalCenter: parent.verticalCenter; text: "Sentences a day: " + (area.voice ? area.voice.limit : 0) }
                Button { text: "\u2212"; onTapped: area.voice.setLimit(area.voice.limit - 10) }
                Button { text: "+"; onTapped: area.voice.setLimit(area.voice.limit + 10) }
            }
            Button { text: "Close"; onTapped: area.close() }
        }
    }
}
