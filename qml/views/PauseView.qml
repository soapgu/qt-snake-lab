import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtSnakeLab 1.0

FocusScope {
    id: root
    required property PauseViewModel viewModel

    readonly property Item defaultFocusItem: resumeButton

    Rectangle {
        anchors.fill: parent
        color: Theme.overlay
    }

    MouseArea { anchors.fill: parent }

    ColumnLayout {
        anchors.centerIn: parent
        spacing: 20

        Label {
            objectName: "pauseTitle"
            Layout.alignment: Qt.AlignHCenter
            text: root.viewModel.pauseText
            font.pixelSize: Theme.overlayTitleSize
            color: Theme.accent
        }

        Button {
            id: resumeButton
            objectName: "resumeGameButton"
            Layout.alignment: Qt.AlignHCenter
            text: qsTr("继续游戏")
            focus: true
            onClicked: root.viewModel.resumeGame()
        }

        RowLayout {
            Layout.alignment: Qt.AlignHCenter

            Button {
                objectName: "pausedRestartGameButton"
                text: qsTr("重新开始")
                onClicked: root.viewModel.restartGame()
            }

            Button {
                objectName: "pausedReturnHomeButton"
                text: qsTr("返回首页")
                onClicked: root.viewModel.goHome()
            }
        }
    }
}
