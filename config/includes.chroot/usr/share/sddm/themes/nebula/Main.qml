import QtQuick 2.15

// Keep the greeter deliberately conservative: SDDM's Qt Quick scene owns
// the window size. Avoid Screen attached properties and animated effects,
// which can leave the greeter blank on software-rendered/basic VGA systems.
Rectangle {
    id: root
    anchors.fill: parent
    color: "#03091a"
    focus: true
    property string loginMessage: ""

    Image {
        anchors.fill: parent
        source: "background.svg"
        fillMode: Image.PreserveAspectCrop
        asynchronous: false
        opacity: 0.96
    }

    Rectangle {
        anchors.fill: parent
        color: "#55030a1b"
    }

    Column {
        id: heading
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: parent.top
        anchors.topMargin: Math.max(24, parent.height * 0.07)
        spacing: 5

        Image {
            anchors.horizontalCenter: parent.horizontalCenter
            width: Math.min(150, root.height * 0.20)
            height: width
            source: "file:///usr/share/icons/hicolor/512x512/apps/dg-os-nebula.png"
            fillMode: Image.PreserveAspectFit
            smooth: true
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: "DG OS"
            color: "#eaf5ff"
            font.pixelSize: 26
            font.letterSpacing: 8
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: "NEBULA"
            color: "#b8dfff"
            font.pixelSize: 54
            font.letterSpacing: 6
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: "A NEW UNIVERSE OF COMPUTING"
            color: "#c5dcff"
            font.pixelSize: 12
            font.letterSpacing: 2
        }
    }

    Rectangle {
        id: panel
        width: Math.min(440, root.width - 40)
        height: 330
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.verticalCenter: parent.verticalCenter
        anchors.verticalCenterOffset: Math.min(95, root.height * 0.12)
        radius: 18
        color: "#e607152f"
        border.width: 1
        border.color: "#805d9dff"

        Column {
            anchors.fill: parent
            anchors.margins: 28
            spacing: 13

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: "Prihlásenie"
                color: "white"
                font.pixelSize: 26
            }

            Rectangle {
                width: parent.width
                height: 46
                radius: 8
                color: "#6507142d"
                border.color: "#806da8e8"

                TextInput {
                    id: username
                    anchors.fill: parent
                    anchors.leftMargin: 13
                    anchors.rightMargin: 13
                    verticalAlignment: TextInput.AlignVCenter
                    text: "nebula"
                    color: "white"
                    font.pixelSize: 17
                    selectByMouse: true
                    KeyNavigation.tab: password
                    Keys.onReturnPressed: password.forceActiveFocus()
                }
            }

            Rectangle {
                width: parent.width
                height: 46
                radius: 8
                color: "#6507142d"
                border.color: "#806da8e8"

                TextInput {
                    id: password
                    anchors.fill: parent
                    anchors.leftMargin: 13
                    anchors.rightMargin: 13
                    verticalAlignment: TextInput.AlignVCenter
                    color: "white"
                    font.pixelSize: 17
                    echoMode: TextInput.Password
                    focus: true
                    selectByMouse: true
                    KeyNavigation.backtab: username
                    onTextChanged: root.loginMessage = "Vstup: " + password.text.length + "/6"
                    onAccepted: {
                        root.loginMessage = "Odosielam prihlásenie…"
                        sddm.login(username.text, password.text, sessionModel.lastIndex)
                    }
                }
            }

            Text {
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                text: root.loginMessage
                color: "#ffb8c5"
                font.pixelSize: 13
            }

            Rectangle {
                width: parent.width
                height: 48
                radius: 24
                color: "#176fe8"
                border.color: "#70caff"
                Text {
                    anchors.centerIn: parent
                    text: "Prihlásiť sa"
                    color: "white"
                    font.pixelSize: 18
                    font.bold: true
                }
                MouseArea {
                    anchors.fill: parent
                    onClicked: sddm.login(username.text, password.text, sessionModel.lastIndex)
                }
            }

            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                spacing: 24
                Text {
                    text: "Reštartovať"
                    color: "#dbeaff"
                    font.pixelSize: 14
                    MouseArea { anchors.fill: parent; onClicked: sddm.reboot() }
                }
                Text {
                    text: "Vypnúť"
                    color: "#dbeaff"
                    font.pixelSize: 14
                    MouseArea { anchors.fill: parent; onClicked: sddm.powerOff() }
                }
            }
        }
    }

    Connections {
        target: sddm
        function onLoginFailed() {
            root.loginMessage = "Prihlásenie sa nepodarilo. Skontrolujte údaje."
            password.text = ""
            password.forceActiveFocus()
        }
    }

    Component.onCompleted: password.forceActiveFocus()
    Keys.onReturnPressed: sddm.login(username.text, password.text, sessionModel.lastIndex)
}
