import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtSnakeLab 1.0

ColumnLayout {
    id: root
    required property GameStatusViewModel viewModel
    spacing: 10

    Label {
        objectName: "currentScore"
        text: qsTr("分数 %1").arg(root.viewModel.score)
        font.pixelSize: 24
        color: Theme.accent
    }

    Label {
        objectName: "gameBestScore"
        text: qsTr("最高分 %1").arg(root.viewModel.bestScore)
        color: Theme.text
    }

    Label {
        objectName: "snakeLength"
        text: qsTr("长度 %1").arg(root.viewModel.snakeLength)
        color: Theme.text
    }

    Label {
        text: qsTr("%1 · 每步 %2 毫秒").arg(root.viewModel.difficultyName).arg(root.viewModel.intervalMs)
        color: Theme.mutedText
    }
}
