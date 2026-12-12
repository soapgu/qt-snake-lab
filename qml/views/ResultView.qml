import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtSnakeLab 1.0

FocusScope {
    id: root
    required property ResultViewModel viewModel

    readonly property Item defaultFocusItem: restartButton

    Rectangle {
        anchors.fill: parent
        color: Theme.overlay
    }

    MouseArea { anchors.fill: parent }

    ColumnLayout {
        anchors.centerIn: parent
        spacing: 12

        Label {
            objectName: "resultTitle"
            Layout.alignment: Qt.AlignHCenter
            text: root.viewModel.won ? qsTr("胜利") : qsTr("本局结束")
            font.pixelSize: Theme.overlayTitleSize
            color: Theme.accent
        }

        Label {
            objectName: "resultReason"
            Layout.alignment: Qt.AlignHCenter
            text: root.viewModel.resultText
            color: Theme.text
        }

        Label {
            objectName: "resultScore"
            Layout.alignment: Qt.AlignHCenter
            text: qsTr("本局 %1 分 · 最高 %2 分").arg(root.viewModel.score).arg(root.viewModel.bestScore)
            color: Theme.text
        }

        RowLayout {
            Layout.alignment: Qt.AlignHCenter

            Button {
                id: restartButton
                objectName: "restartGameButton"
                text: qsTr("再玩一次")
                focus: true
                onClicked: root.viewModel.restartGame()
            }

            Button {
                objectName: "returnHomeButton"
                text: qsTr("返回首页")
                onClicked: root.viewModel.goHome()
            }
        }
    }
}
