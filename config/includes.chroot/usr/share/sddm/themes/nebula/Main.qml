import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import SddmComponents 2.0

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
        asynchronous: true
    }

    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0.0; color: "#25030a1b" }
            GradientStop { position: 0.55; color: "#55030a1b" }
            GradientStop { position: 1.0; color: "#99030a1b" }
        }
    }

    Column {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: parent.top
        anchors.topMargin: parent.height * 0.105
        spacing: 5
        Text { anchors.horizontalCenter: parent.horizontalCenter; text: "DG OS"; color: "#eaf5ff"; font.pixelSize: 32; font.letterSpacing: 10 }
        Text { anchors.horizontalCenter: parent.horizontalCenter; text: "NEBULA"; color: "#b8dfff"; font.pixelSize: 76; font.weight: Font.Light; font.letterSpacing: 8 }
        Rectangle { anchors.horizontalCenter: parent.horizontalCenter; width: 300; height: 2; radius: 1; gradient: Gradient { GradientStop { position: 0; color: "#00baff" } GradientStop { position: 1; color: "#a42cff" } } }
    }

    Rectangle {
        id: panel
        width: Math.min(470, parent.width * 0.88)
        height: 390
        anchors.centerIn: parent
        radius: 24
        color: "#bd07152f"
        border.width: 1
        border.color: "#805d9dff"

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 34
            spacing: 15
            Text { Layout.alignment: Qt.AlignHCenter; text: "◉"; color: "#b9dfff"; font.pixelSize: 54 }
            Text { Layout.alignment: Qt.AlignHCenter; text: "Prihlásenie"; color: "white"; font.pixelSize: 27; font.weight: Font.Medium }
            TextField {
                id: username
                Layout.fillWidth: true
                Layout.preferredHeight: 48
                text: userModel.lastUser
                placeholderText: "Používateľ"
                color: "white"
                placeholderTextColor: "#a9b8d1"
                font.pixelSize: 17
                background: Rectangle { radius: 9; color: "#6507142d"; border.color: "#806da8e8" }
                onAccepted: password.forceActiveFocus()
            }
            TextField {
                id: password
                Layout.fillWidth: true
                Layout.preferredHeight: 48
                placeholderText: "Heslo"
                echoMode: TextInput.Password
                color: "white"
                placeholderTextColor: "#a9b8d1"
                font.pixelSize: 17
                background: Rectangle { radius: 9; color: "#6507142d"; border.color: "#806da8e8" }
                onAccepted: sddm.login(username.text, password.text, sessionModel.lastIndex)
            }
            Text { Layout.alignment: Qt.AlignHCenter; text: loginMessage; color: "#ffb8c5"; font.pixelSize: 13 }
            Button {
                Layout.fillWidth: true
                Layout.preferredHeight: 52
                text: "Prihlásiť sa   ›"
                onClicked: sddm.login(username.text, password.text, sessionModel.lastIndex)
                contentItem: Text { text: parent.text; color: "white"; font.pixelSize: 19; font.bold: true; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                background: Rectangle { radius: 25; gradient: Gradient { GradientStop { position: 0; color: "#087dff" } GradientStop { position: 1; color: "#5630d9" } }; border.color: "#70caff"; border.width: 1 }
            }
            RowLayout {
                Layout.fillWidth: true
                Item { Layout.fillWidth: true }
                ComboBox { id: sessionBox; model: sessionModel; textRole: "name"; currentIndex: sessionModel.lastIndex; onActivated: sessionModel.lastIndex = currentIndex; Layout.preferredWidth: 150 }
                Button { text: "Reštartovať"; onClicked: sddm.reboot(); palette.buttonText: "#dbeaff" }
                Button { text: "Vypnúť"; onClicked: sddm.powerOff(); palette.buttonText: "#dbeaff" }
            }
        }
    }

    property string loginMessage: ""
    Connections {
        target: sddm
        function onLoginFailed() { root.loginMessage = "Prihlásenie sa nepodarilo. Skontrolujte údaje."; password.text = ""; password.forceActiveFocus() }
    }
    Component.onCompleted: username.forceActiveFocus()
    Keys.onReturnPressed: sddm.login(username.text, password.text, sessionModel.lastIndex)
}
