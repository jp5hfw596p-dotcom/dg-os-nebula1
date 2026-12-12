import QtQuick 2.15
import QtQuick.Window 2.15

Rectangle {
    id: root
    // Match the actual display geometry; fixed 1920x1080 dimensions clipped
    // the login controls on the 1280x720 QEMU framebuffer.
    width: Screen.width
    height: Screen.height
    color: "#03091a"
    focus: true

    Image {
        id: nebulaBackground
        anchors.fill: parent
        source: "background.svg"
        fillMode: Image.PreserveAspectCrop
        asynchronous: false
        opacity: 0.96
    }

    Rectangle { anchors.fill: parent; color: "#55030a1b" }

    // Subtle animated orbital light on the login screen.
    Item {
        id: brand
        width: 250
        height: 250
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: parent.top
        anchors.topMargin: root.height * 0.025
        Rectangle {
            anchors.fill: parent
            radius: width / 2
            color: "transparent"
            border.width: 3
            border.color: "#38bfff"
            opacity: 0.55
            SequentialAnimation on opacity {
                loops: Animation.Infinite
                NumberAnimation { to: 0.95; duration: 2200; easing.type: Easing.InOutSine }
                NumberAnimation { to: 0.35; duration: 2200; easing.type: Easing.InOutSine }
            }
        }
        Item {
            id: orbitingLight
            anchors.fill: parent
            Rectangle {
                width: 14
                height: 14
                radius: 7
                x: (brand.width - width) / 2
                y: 1
                color: "#56efff"
                border.width: 2
                border.color: "#d8ffff"
                SequentialAnimation on opacity {
                    loops: Animation.Infinite
                    NumberAnimation { to: 1.0; duration: 900 }
                    NumberAnimation { to: 0.42; duration: 900 }
                }
            }
            RotationAnimation on rotation {
                loops: Animation.Infinite
                from: 0
                to: 360
                duration: 5200
                direction: RotationAnimation.Clockwise
            }
        }
        Image {
            id: emblem
            anchors.fill: parent
            source: "file:///usr/share/icons/hicolor/512x512/apps/dg-os-nebula.png"
            fillMode: Image.PreserveAspectFit
            smooth: true
            opacity: 1.0
            scale: 1.0
        }
    }

    Column {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: parent.top
        anchors.topMargin: parent.height * 0.255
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
            SequentialAnimation on opacity {
                loops: Animation.Infinite
                NumberAnimation { to: 0.35; duration: 1800 }
                NumberAnimation { to: 1.0; duration: 1800 }
            }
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
        anchors.verticalCenterOffset: 35
        radius: 22
        color: "#e607152f"
        border.width: 1
        border.color: "#805d9dff"
        // Keep the login controls visible immediately. A startup animation
        // left the panel fully transparent in the headless QEMU greeter.
        opacity: 1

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
                width: parent.width; height: 48; radius: 8
                color: "#6507142d"; border.color: "#806da8e8"
                TextInput {
                    id: username
                    anchors.fill: parent
                    anchors.leftMargin: 14; anchors.rightMargin: 14
                    verticalAlignment: TextInput.AlignVCenter
                    text: (userModel.lastUser && userModel.lastUser.length > 0) ? userModel.lastUser : "nebula"
                    color: "white"; font.pixelSize: 17; selectByMouse: true; focus: false
                    Text {
                        anchors.fill: parent; verticalAlignment: Text.AlignVCenter
                        text: username.text.length === 0 ? "Používateľ" : ""
                        color: "#a9b8d1"; font.pixelSize: 17
                        visible: username.text.length === 0
                    }
                    KeyNavigation.tab: password
                    Keys.onTabPressed: password.forceActiveFocus()
                    Keys.onReturnPressed: password.forceActiveFocus()
                }
            }
            Rectangle {
                width: parent.width; height: 48; radius: 8
                color: "#6507142d"; border.color: "#806da8e8"
                TextInput {
                    id: password
                    anchors.fill: parent
                    anchors.leftMargin: 14; anchors.rightMargin: 14
                    verticalAlignment: TextInput.AlignVCenter
                    color: "white"; font.pixelSize: 17
                    focus: true
                    echoMode: TextInput.Password
                    KeyNavigation.backtab: username
                    selectByMouse: true
                    Text {
                        anchors.fill: parent; verticalAlignment: Text.AlignVCenter
                        text: password.text.length === 0 ? "Heslo" : ""
                        color: "#a9b8d1"; font.pixelSize: 17
                        visible: password.text.length === 0
                    }
                    onTextChanged: console.log("NEBULA_PASSWORD_INPUT_LENGTH=" + password.text.length)
                    onAccepted: {
                        console.log("NEBULA_LOGIN_SUBMITTED user=" + username.text)
                        sddm.login(username.text, password.text, sessionModel.lastIndex)
                    }
                }
            }
            Text {
                id: message
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                text: root.loginMessage
                color: "#ffb8c5"; font.pixelSize: 13
            }
            Rectangle {
                width: parent.width; height: 50; radius: 25
                gradient: Gradient {
                    GradientStop { position: 0; color: "#087dff" }
                    GradientStop { position: 1; color: "#5630d9" }
                }
                border.color: "#70caff"
                Text {
                    anchors.centerIn: parent
                    text: "Prihlásiť sa   ›"
                    color: "white"; font.pixelSize: 19; font.bold: true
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
                    text: "Reštartovať"; color: "#dbeaff"; font.pixelSize: 14
                    MouseArea { anchors.fill: parent; onClicked: sddm.reboot() }
                }
                Text {
                    text: "Vypnúť"; color: "#dbeaff"; font.pixelSize: 14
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
    // Username is pre-filled, so focus the password field for keyboard-first login.
    Component.onCompleted: Qt.callLater(function() { password.forceActiveFocus() })
    Keys.onReturnPressed: sddm.login(username.text, password.text, sessionModel.lastIndex)
}
