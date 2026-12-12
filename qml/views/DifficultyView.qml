import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtSnakeLab 1.0

ColumnLayout {
    id: root
    required property DifficultyViewModel viewModel
    spacing: 12

    Label {
        text: qsTr("难度")
        color: Theme.text
    }

    ComboBox {
        objectName: "difficultySelect"
        Layout.fillWidth: true
        Accessible.name: qsTr("难度")
        model: [qsTr("简单"), qsTr("普通"), qsTr("困难")]
        currentIndex: root.viewModel.selectedDifficulty
        enabled: root.viewModel.canSelectDifficulty
        onActivated: index => root.viewModel.selectDifficulty(index)
    }

    RowLayout {
        Layout.fillWidth: true

        Label {
            objectName: "difficultyInterval"
            Layout.fillWidth: true
            text: qsTr("每步 %1 毫秒").arg(root.viewModel.selectedIntervalMs)
            color: Theme.mutedText
        }

        Label {
            objectName: "difficultyBestScore"
            text: qsTr("最高分 %1").arg(root.viewModel.selectedBestScore)
            color: Theme.accent
        }
    }
}
