import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Caliburn.Micro.Qt 1.0
import QtSnakeLab 1.0

FocusScope {
    id: root
    required property HomeViewModel viewModel
    focus: true

    ColumnLayout {
        anchors.centerIn: parent
        spacing: 32

        Label {
            objectName: "homeTitle"
            Layout.alignment: Qt.AlignHCenter
            text: qsTr("贪吃蛇")
            color: Theme.accent
            font.pixelSize: 60
            font.bold: true
        }

        ViewHost {
            objectName: "difficultyHost"
            Layout.preferredWidth: 320
            Layout.preferredHeight: item ? item.implicitHeight : 0
            model: root.viewModel.difficulty
        }

        Button {
            focus: true
            objectName: "startGameButton"
            Layout.fillWidth: true
            text: qsTr("开始游戏")
            enabled: root.viewModel.canStartGame
            onClicked: root.viewModel.startGame()
        }
    }
}
