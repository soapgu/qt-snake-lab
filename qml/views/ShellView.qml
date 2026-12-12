import QtQuick
import QtQuick.Controls
import Caliburn.Micro.Qt 1.0
import QtSnakeLab 1.0

ApplicationWindow {
    id: root
    objectName: "snakeShell"
    required property ShellViewModel viewModel

    width: 1280
    height: 800
    minimumWidth: 800
    minimumHeight: 600
    title: qsTr("贪吃蛇")
    color: Theme.background

    onActiveChanged: {
        if (!active)
            viewModel.windowDeactivated()
    }

    header: Item {
        implicitHeight: 72

        Button {
            objectName: "closeButton"
            anchors.right: parent.right
            anchors.rightMargin: 32
            anchors.verticalCenter: parent.verticalCenter
            text: qsTr("退出")
            onClicked: root.viewModel.closeWindow()
        }
    }

    ViewHost {
        objectName: "homeHost"
        focus: true
        anchors.fill: parent
        // 静态检查器无法识别通过模板 Conductor 继承的属性。
        model: root.viewModel.activeItem // qmllint disable missing-property
    }
}
