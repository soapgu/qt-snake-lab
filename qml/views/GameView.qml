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

    readonly property Item focusTarget: root.Window.window && root.Window.window.active
                                        ? (overlayHost.item || (root.viewModel.board.canTurn ? boardHost.item : null))
                                        : null

    onFocusTargetChanged: {
        if (focusTarget)
            focusTarget.forceActiveFocus()
    }

    Keys.priority: Keys.AfterItem
    Keys.onPressed: event => {
        if (event.accepted || event.isAutoRepeat || event.modifiers !== Qt.NoModifier)
            return

        if ((event.key === Qt.Key_Space || event.key === Qt.Key_Escape) && root.viewModel.canPauseGame) {
            root.viewModel.pauseGame()
            event.accepted = true
        } else if (event.key === Qt.Key_Space && root.viewModel.canResumeGame) {
            root.viewModel.resumeGame()
            event.accepted = true
        }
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

            Item {
                Layout.preferredWidth: root.boardSize
                Layout.preferredHeight: root.boardSize

                ViewHost {
                    id: boardHost
                    objectName: "boardHost"
                    anchors.fill: parent
                    focus: true
                    model: root.viewModel.board
                }

                ViewHost {
                    id: overlayHost
                    objectName: "overlayHost"
                    anchors.fill: parent
                    visible: item !== null
                    model: root.viewModel.activeItem
                }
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

                Button {
                    objectName: "pauseGameButton"
                    text: qsTr("暂停")
                    enabled: root.viewModel.canPauseGame
                    onClicked: root.viewModel.pauseGame()
                }
            }
        }
    }
}
