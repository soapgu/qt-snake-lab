import QtQuick
import QtQuick.Controls
import QtSnakeLab 1.0

Item {
    required property HomeViewModel viewModel

    Label {
        objectName: "homeTitle"
        anchors.centerIn: parent
        text: qsTr("贪吃蛇")
        color: "#a9ed9d"
        font.pixelSize: 60
        font.bold: true
    }
}
