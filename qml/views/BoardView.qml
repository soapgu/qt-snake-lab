pragma ComponentBehavior: Bound

import QtQuick
import QtSnakeLab 1.0

FocusScope {
    id: root
    objectName: "boardView"
    focus: true
    required property BoardViewModel viewModel

    Accessible.role: Accessible.Graphic
    Accessible.name: qsTr("贪吃蛇棋盘")

    Keys.priority: Keys.AfterItem
    Keys.onPressed: event => {
        if (event.accepted || event.isAutoRepeat || (event.modifiers & ~Qt.KeypadModifier) !== Qt.NoModifier
                || !root.viewModel.canTurn)
            return

        let direction
        switch (event.key) {
        case Qt.Key_Up:
        case Qt.Key_W: direction = GameEnums.Direction.Up; break
        case Qt.Key_Down:
        case Qt.Key_S: direction = GameEnums.Direction.Down; break
        case Qt.Key_Left:
        case Qt.Key_A: direction = GameEnums.Direction.Left; break
        case Qt.Key_Right:
        case Qt.Key_D: direction = GameEnums.Direction.Right; break
        default: return
        }

        root.viewModel.turn(direction)
        event.accepted = true
    }

    Grid {
        id: grid
        columns: root.viewModel.model.columns

        Repeater {
            model: root.viewModel.model

            delegate: Rectangle {
                id: cell
                required property int cellType

                width: root.width / grid.columns
                height: root.height / root.viewModel.model.rows
                color: cellType === GameEnums.CellType.Head ? Theme.accent
                       : cellType === GameEnums.CellType.Body ? Theme.snakeBody
                       : cellType === GameEnums.CellType.Food ? Theme.food : Theme.board
                border.width: 1
                border.color: Theme.background

                Item {
                    anchors.fill: parent
                    visible: cell.cellType === GameEnums.CellType.Head
                    rotation: root.viewModel.direction === GameEnums.Direction.Up ? -90
                              : root.viewModel.direction === GameEnums.Direction.Down ? 90
                              : root.viewModel.direction === GameEnums.Direction.Left ? 180 : 0

                    Repeater {
                        model: 2

                        Rectangle {
                            required property int index
                            width: Math.max(2, parent.width * 0.12)
                            height: width
                            radius: width / 2
                            x: parent.width * 0.62
                            y: parent.height * (index === 0 ? 0.24 : 0.64)
                            color: Theme.board
                        }
                    }
                }
            }
        }
    }
}
