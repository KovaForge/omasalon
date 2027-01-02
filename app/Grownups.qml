import QtQuick
import OmaSalon

// The grown-ups' corner: a small button, then three numbers written as words, which a child who cannot read
// does not get past. Behind it: what the voice is, its key and its daily limit.
Item {
    id: area
    objectName: "grownups"
    property var voice: null
    property var look
    property var spot: [0, 0, 64]      // where the button sits, in stage points of the window's layout
    property real fit: 1
    property point corner              // of the stage in the window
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
        scale: finger.pressed ? 1.15 : 1
        Behavior on scale { NumberAnimation { duration: 150 } }
        Text { anchors.centerIn: parent; text: "\u2699"; font.pixelSize: parent.width * 0.6; color: area.look.lid }
        MouseArea {
            id: finger
            anchors.centerIn: parent
            width: Math.max(64, cog.width) // also where the window is small
            height: width
            preventStealing: true
            onClicked: area.ask()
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

        // The title and Close stay where they are. What lies between them scrolls when the window is too low for it.
        Item {
            id: panel
            objectName: "grownups-panel"
            visible: area.page === "panel"
            anchors.centerIn: parent
            width: Math.min(parent.width - 64, 760)
            readonly property int gap: talkRow.visible ? 8 : 14
            height: Math.min(parent.height - 16, title.height + parts.height + close.height + 2 * gap)
            onVisibleChanged: scroll.contentY = 0

            Line { id: title; text: "For grown-ups: the visitors' voices"; font.pixelSize: 30; font.bold: true }
            Flickable {
                id: scroll
                objectName: "grownups-scroll"
                y: title.height + panel.gap
                width: parent.width
                height: parent.height - y - close.height - panel.gap
                contentWidth: width
                contentHeight: parts.height
                boundsBehavior: Flickable.StopAtBounds
                interactive: contentHeight > height
                clip: true

                Column {
                    id: parts
                    width: scroll.width
                    spacing: panel.gap
                    // While the camera is on, its picture needs the room: Close has to stay in the window.
                    Line { visible: !camera.scanning; text: "With a MiniMax key, visitors speak with voices made by AI. The game then sends to MiniMax (api.minimax.io): the game's visitor (name, sex, age group, character), the moment of the visit, the wish and how far it has come, what was done to the hair, whether it is even, the salon's colours, the visitor's last sentences, and the sentence to be spoken. It also says that the player is a child." }
                    Line { visible: !camera.scanning && !(area.voice && area.voice.talking); text: "Nothing else about your child is sent: no name, no microphone and no picture." }
                    Line { visible: !camera.scanning; text: "The camera is on only while you scan the key, and no picture is kept. Each new sentence costs a little on your MiniMax account, up to the daily number below. Without a key the game works as before." }
                    Line { visible: talkRow.visible; text: "Talking is for a grown-up: only somebody aged 16 or over should use the microphone button, as MiniMax does not let anybody younger give it personal information. The device turns your speech into text; no sound is stored or sent. Names, places, ages and phone numbers are taken out, but this can miss some. The text goes to MiniMax, which stores it in the United States and may use it to improve its service. Each answer counts as one sentence." }
                    Row {
                        id: talkRow
                        spacing: 14
                        visible: !camera.scanning && !!area.voice && area.voice.earHere && area.voice.key
                        Line { width: Math.min(implicitWidth, parts.width - talkSwitch.width - parent.spacing); anchors.verticalCenter: parent.verticalCenter; text: "Talking with visitors: " + (area.voice && area.voice.talking ? "on" : "off") }
                        Button { id: talkSwitch; objectName: "talk-switch"; text: area.voice && area.voice.talking ? "Turn off" : "Turn on"; onTapped: area.voice.setTalking(!area.voice.talking) }
                    }
                    Line {
                        font.bold: true
                        text: !area.voice ? "" : area.voice.key ? "Voices are on. Sentences paid for today: " + area.voice.used + " of " + area.voice.limit + "."
                            : "Voices are off: there is no key."
                    }
                    Scanner {
                        id: camera
                    onScanningChanged: scroll.contentY = 0 // its picture is at the top then
                        visible: scanning
                        width: parent.width
                        height: visible ? Math.min(parent.width * 0.45, 300) : 0
                        onFound: key => area.voice.saveKey(key)
                    }
                    Line { visible: camera.scanning; text: camera.trouble || "Show the camera a QR code that holds your key." }
                    Flow { // wide text puts the second one underneath
                        width: parent.width
                        spacing: 14
                        Button { text: camera.scanning ? "Stop the camera" : "Scan the key"; onTapped: camera.scanning = !camera.scanning }
                        Button { visible: area.voice !== null && area.voice.key; text: "Remove the key"; onTapped: area.voice.removeKey() }
                    }
                    Row {
                        spacing: 14
                        Line { width: Math.min(implicitWidth, parts.width - less.width - more.width - 2 * parent.spacing); anchors.verticalCenter: parent.verticalCenter; text: "Sentences a day: " + (area.voice ? area.voice.limit : 0) }
                        Button { id: less; text: "\u2212"; onTapped: area.voice.setLimit(area.voice.limit - 10) }
                        Button { id: more; text: "+"; onTapped: area.voice.setLimit(area.voice.limit + 10) }
                    }
                }
            }
            Rectangle { // shows that there is more, and where one is
                visible: scroll.interactive
                x: parent.width + 8
                y: scroll.y + scroll.visibleArea.yPosition * scroll.height
                width: 6
                height: scroll.visibleArea.heightRatio * scroll.height
                radius: 3
                color: area.look.lid
            }
            Button { id: close; y: parent.height - height; text: "Close"; onTapped: area.close() }
        }
    }
}
