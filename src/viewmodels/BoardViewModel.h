#pragma once

#include "BoardCellModel.h"

#include <CaliburnMicroQt/ViewModelBase.h>
#include <memory>

class IWindowManager;

namespace snake {

class GameSessionService;

class BoardViewModel final : public ViewModelBase
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("由应用装配层创建")
    Q_PROPERTY(snake::BoardCellModel *model READ model CONSTANT)
    Q_PROPERTY(int direction READ direction NOTIFY directionChanged)
    Q_PROPERTY(bool canTurn READ canTurn NOTIFY canTurnChanged)

public:
    BoardViewModel(GameSessionService &session, std::shared_ptr<IWindowManager> windows);

    BoardCellModel *model() { return &m_model; }
    int direction() const { return m_direction; }
    bool canTurn() const { return m_canTurn; }

    void setInteractionEnabled(bool enabled);
    Q_INVOKABLE void turn(int direction);

signals:
    void directionChanged();
    void canTurnChanged();

private:
    void refresh();
    void updateAvailability();

    GameSessionService &m_session;
    std::shared_ptr<IWindowManager> m_windows;
    BoardCellModel m_model;
    int m_direction = static_cast<int>(GameEnumsQml::Direction::Right);
    bool m_interactionEnabled = false;
    bool m_canTurn = false;
};

} // namespace snake
