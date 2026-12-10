import QtQuick
import QtQuick.Controls

Rectangle {
    id: root
    width: 800
    height: 520
    color: "#11152b"

    Image {
        anchors.fill: parent
        source: "nebula-wallpaper.svg"
        fillMode: Image.PreserveAspectCrop
        opacity: 0.62
    }

    Column {
        anchors.centerIn: parent
        spacing: 18
        Text {
            text: "DG OS NEBULA"
            color: "#f3f6ff"
            font.pixelSize: 34
            font.bold: true
            anchors.horizontalCenter: parent.horizontalCenter
        }
        Text {
            text: "Preparing your new desktop experience"
            color: "#80eaff"
            font.pixelSize: 17
            anchors.horizontalCenter: parent.horizontalCenter
        }
    }
}
