import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtSnakeLab 1.0

FocusScope {
    id: root
    required property PauseViewModel viewModel

    Rectangle {
        anchors.fill: parent
        color: "#dc101711"
    }

    MouseArea { anchors.fill: parent }

    ColumnLayout {
        anchors.centerIn: parent
        spacing: 20

        Label {
            objectName: "pauseTitle"
            Layout.alignment: Qt.AlignHCenter
            text: root.viewModel.pauseText
            font.pixelSize: 30
            color: "#a9ed9d"
        }

        Button {
            objectName: "resumeGameButton"
            Layout.alignment: Qt.AlignHCenter
            text: qsTr("继续游戏")
            focus: true
            onClicked: root.viewModel.resumeGame()
        }
    }
}
