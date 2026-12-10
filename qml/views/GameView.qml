import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtSnakeLab 1.0

Item {
    id: root
    required property GameViewModel viewModel

    ColumnLayout {
        anchors.centerIn: parent
        spacing: 24

        Label {
            Layout.alignment: Qt.AlignHCenter
            objectName: "gameStatus"
            text: root.viewModel.statusText
            color: "#a9ed9d"
            font.pixelSize: 36
        }

        Button {
            objectName: "returnHomeButton"
            Layout.alignment: Qt.AlignHCenter
            text: qsTr("返回首页")
            enabled: root.viewModel.canGoHome
            onClicked: root.viewModel.goHome()
        }
    }
}
