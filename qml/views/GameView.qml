import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Caliburn.Micro.Qt 1.0
import QtSnakeLab 1.0

Item {
    id: root
    required property GameViewModel viewModel

    readonly property bool wide: width >= 700
    readonly property int inset: 24
    readonly property int panelWidth: 176
    readonly property real boardSize: Math.max(0, Math.floor(Math.min(
        width - 2 * inset - (wide ? panelWidth + inset : 0),
        height - 2 * inset
    ) / viewModel.board.model.columns) * viewModel.board.model.columns)

    readonly property bool boardCanFocus: boardHost.item !== null
                                          && root.Window.window !== null && root.Window.window.active
                                          && root.viewModel.board.canTurn

    onBoardCanFocusChanged: {
        if (boardCanFocus)
            boardHost.item.forceActiveFocus()
    }

    Flickable {
        anchors.fill: parent
        contentWidth: width
        contentHeight: gameLayout.implicitHeight + 2 * root.inset
        clip: true

        GridLayout {
            id: gameLayout
            x: (parent.width - width) / 2
            y: root.inset
            columns: root.wide ? 2 : 1
            columnSpacing: root.inset
            rowSpacing: root.inset

            ViewHost {
                id: boardHost
                objectName: "boardHost"
                focus: true
                Layout.preferredWidth: root.boardSize
                Layout.preferredHeight: root.boardSize
                model: root.viewModel.board
            }

            ColumnLayout {
                Layout.alignment: Qt.AlignTop
                Layout.preferredWidth: root.panelWidth
                spacing: 16

                ViewHost {
                    objectName: "gameStatusHost"
                    Layout.fillWidth: true
                    Layout.preferredHeight: item ? item.implicitHeight : 0
                    model: root.viewModel.status
                }

                Label {
                    objectName: "gameStatus"
                    text: root.viewModel.statusText
                    color: "#c3d1c1"
                }

                Button {
                    objectName: "returnHomeButton"
                    text: qsTr("返回首页")
                    enabled: root.viewModel.canGoHome
                    onClicked: root.viewModel.goHome()
                }
            }
        }
    }
}
