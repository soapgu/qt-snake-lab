#include "BoardViewModel.h"
#include "GameSessionService.h"

#include <CaliburnMicroQt/IWindowManager.h>
#include <stdexcept>
#include <utility>

namespace snake {
namespace {

int toQmlDirection(Direction direction)
{
    using QmlDirection = GameEnumsQml::Direction;
    switch (direction) {
    case Direction::Up: return static_cast<int>(QmlDirection::Up);
    case Direction::Down: return static_cast<int>(QmlDirection::Down);
    case Direction::Left: return static_cast<int>(QmlDirection::Left);
    case Direction::Right: return static_cast<int>(QmlDirection::Right);
    }
    return static_cast<int>(QmlDirection::Right);
}

std::optional<Direction> fromQmlDirection(int direction)
{
    switch (direction) {
    case static_cast<int>(GameEnumsQml::Direction::Up): return Direction::Up;
    case static_cast<int>(GameEnumsQml::Direction::Down): return Direction::Down;
    case static_cast<int>(GameEnumsQml::Direction::Left): return Direction::Left;
    case static_cast<int>(GameEnumsQml::Direction::Right): return Direction::Right;
    default: return std::nullopt;
    }
}

} // namespace

BoardViewModel::BoardViewModel(GameSessionService &session, std::shared_ptr<IWindowManager> windows)
    : m_session(session), m_windows(std::move(windows))
{
    if (!m_windows)
        throw std::invalid_argument("棋盘需要窗口服务");
    m_model.setParent(this);
    connect(&m_session, &GameSessionService::snapshotChanged, this, &BoardViewModel::refresh);
    connect(&m_session, &GameSessionService::stateChanged, this, &BoardViewModel::updateAvailability);
    connect(m_windows.get(), &IWindowManager::busyChanged, this, &BoardViewModel::updateAvailability);
    refresh();
}

void BoardViewModel::setInteractionEnabled(bool enabled)
{
    m_interactionEnabled = enabled;
    updateAvailability();
}

void BoardViewModel::turn(int direction)
{
    const auto requested = fromQmlDirection(direction);
    if (m_canTurn && requested)
        m_session.requestDirection(*requested);
}

void BoardViewModel::refresh()
{
    const auto snapshot = m_session.snapshot();
    const int direction = toQmlDirection(snapshot.direction);
    const bool changedDirection = m_direction != direction;
    m_direction = direction;
    m_model.applySnapshot(snapshot);
    if (changedDirection) emit directionChanged();
}

void BoardViewModel::updateAvailability()
{
    setAndNotify(m_canTurn, m_interactionEnabled && m_session.state() == SessionState::Running
                             && !m_windows->busy(), &BoardViewModel::canTurnChanged);
}

} // namespace snake
