#include "PauseViewModel.h"
#include "GameSessionService.h"
#include "GameViewModel.h"

namespace snake {

PauseViewModel::PauseViewModel(GameSessionService &session) : m_reason(session.pauseReason())
{
}

QString PauseViewModel::pauseText() const
{
    switch (m_reason) {
    case PauseReason::WindowInactive: return tr("窗口已失焦");
    case PauseReason::Confirmation: return tr("等待确认");
    case PauseReason::User:
    case PauseReason::None: return tr("游戏已暂停");
    }
    return {};
}

void PauseViewModel::resumeGame()
{
    if (isActive()) {
        if (auto *game = qobject_cast<GameViewModel *>(parentViewModel()))
            game->resumeGame();
    }
}

} // namespace snake
