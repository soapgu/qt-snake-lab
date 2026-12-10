#include "BoardCellModel.h"

namespace snake {

int BoardCellModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_cells.size());
}

QVariant BoardCellModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.model() != this || index.column() != 0 || index.row() >= rowCount())
        return {};

    switch (role) {
    case RowRole: return index.row() / columns();
    case ColumnRole: return index.row() % columns();
    case CellTypeRole: return static_cast<int>(m_cells[index.row()]);
    default: return {};
    }
}

QHash<int, QByteArray> BoardCellModel::roleNames() const
{
    return {{RowRole, "row"}, {ColumnRole, "column"}, {CellTypeRole, "cellType"}};
}

void BoardCellModel::applySnapshot(const GameSnapshot &snapshot)
{
    const auto position = [this](Cell cell) { return cell.y * columns() + cell.x; };
    Cells next{};
    if (snapshot.food)
        next[position(*snapshot.food)] = CellType::Food;
    if (!snapshot.snake.empty()) {
        for (const auto cell : snapshot.snake)
            next[position(cell)] = CellType::Body;
        next[position(snapshot.snake.front())] = CellType::Head;
    }

    const auto previous = m_cells;
    m_cells = next;
    for (int first = 0; first < rowCount();) {
        if (previous[first] == next[first]) {
            ++first;
            continue;
        }

        int end = first + 1;
        while (end < rowCount() && previous[end] != next[end])
            ++end;
        emit dataChanged(index(first), index(end - 1), {CellTypeRole});
        first = end;
    }
}

} // namespace snake
