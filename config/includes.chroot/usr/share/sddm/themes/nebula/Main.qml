import QtQuick 2.15

Rectangle {
    id: root
    width: 1920
    height: 1080
    color: "#03091a"
    focus: true

    Image {
        anchors.fill: parent
        source: "background.svg"
        fillMode: Image.PreserveAspectCrop
        asynchronous: false
    }

    Rectangle {
        anchors.fill: parent
        color: "#55030a1b"
    }

    Column {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: parent.top
        anchors.topMargin: parent.height * 0.075
        spacing: 5

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: "DG OS"
            color: "#eaf5ff"
            font.pixelSize: 30
            font.letterSpacing: 10
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: "NEBULA"
            color: "#b8dfff"
            font.pixelSize: 72
            font.letterSpacing: 8
        }
        Rectangle {
            anchors.horizontalCenter: parent.horizontalCenter
            width: 300
            height: 2
            color: "#35aaff"
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: "A NEW UNIVERSE OF COMPUTING"
            color: "#c5dcff"
            font.pixelSize: 15
            font.letterSpacing: 3
        }
    }

    Rectangle {
        id: panel
        width: Math.min(470, root.width * 0.88)
        height: 370
        anchors.centerIn: parent
        radius: 22
        color: "#e607152f"
        border.width: 1
        border.color: "#805d9dff"

        Column {
            anchors.fill: parent
            anchors.margins: 34
            spacing: 14

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: "Prihlásenie"
                color: "white"
                font.pixelSize: 28
            }

            Rectangle {
                width: parent.width
                height: 48
                radius: 8
                color: "#6507142d"
                border.color: "#806da8e8"
                TextInput {
                    id: username
                    anchors.fill: parent
                    anchors.leftMargin: 14
                    anchors.rightMargin: 14
                    verticalAlignment: TextInput.AlignVCenter
                    text: (userModel.lastUser && userModel.lastUser.length > 0) ? userModel.lastUser : "nebula"
                    color: "white"
                    font.pixelSize: 17
                    selectByMouse: true
                    focus: true
                    Text {
                        anchors.fill: parent
                        verticalAlignment: Text.AlignVCenter
                        text: username.text.length === 0 ? "Používateľ" : ""
                        color: "#a9b8d1"
                        font.pixelSize: 17
                        visible: username.text.length === 0
                    }
                    KeyNavigation.tab: password
                    Keys.onTabPressed: password.forceActiveFocus()
                    Keys.onReturnPressed: password.forceActiveFocus()
                }
            }

            Rectangle {
                width: parent.width
                height: 48
                radius: 8
                color: "#6507142d"
                border.color: "#806da8e8"
                TextInput {
                    id: password
                    anchors.fill: parent
                    anchors.leftMargin: 14
                    anchors.rightMargin: 14
                    verticalAlignment: TextInput.AlignVCenter
                    color: "white"
                    font.pixelSize: 17
                    echoMode: TextInput.Password
                    KeyNavigation.backtab: username
                    selectByMouse: true
                    Text {
                        anchors.fill: parent
                        verticalAlignment: Text.AlignVCenter
                        text: password.text.length === 0 ? "Heslo" : ""
                        color: "#a9b8d1"
                        font.pixelSize: 17
                        visible: password.text.length === 0
                    }
                    Keys.onReturnPressed: sddm.login(username.text, password.text, sessionModel.lastIndex)
                }
            }

            Text {
                id: message
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                text: root.loginMessage
                color: "#ffb8c5"
                font.pixelSize: 13
            }

            Rectangle {
                width: parent.width
                height: 50
                radius: 25
                gradient: Gradient {
                    GradientStop { position: 0; color: "#087dff" }
                    GradientStop { position: 1; color: "#5630d9" }
                }
                border.color: "#70caff"
                Text {
                    anchors.centerIn: parent
                    text: "Prihlásiť sa   ›"
                    color: "white"
                    font.pixelSize: 19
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

    property string loginMessage: ""
    Connections {
        target: sddm
        function onLoginFailed() {
            root.loginMessage = "Prihlásenie sa nepodarilo. Skontrolujte údaje."
            password.text = ""
            password.forceActiveFocus()
        }
    }
    Component.onCompleted: username.forceActiveFocus()
    Keys.onReturnPressed: sddm.login(username.text, password.text, sessionModel.lastIndex)
}
