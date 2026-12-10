#pragma once

#include "GameEnumsQml.h"
#include "GameTypes.h"

#include <QAbstractListModel>
#include <array>

namespace snake {

class BoardCellModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("由棋盘模型持有")
    Q_PROPERTY(int rows READ rows CONSTANT)
    Q_PROPERTY(int columns READ columns CONSTANT)

public:
    enum Role { RowRole = Qt::UserRole + 1, ColumnRole, CellTypeRole };

    int rows() const { return GameSnapshot::boardHeight; }
    int columns() const { return GameSnapshot::boardWidth; }
    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    void applySnapshot(const GameSnapshot &snapshot);

private:
    using CellType = GameEnumsQml::CellType;
    using Cells = std::array<CellType, GameSnapshot::boardWidth * GameSnapshot::boardHeight>;
    Cells m_cells{};
};

} // namespace snake
