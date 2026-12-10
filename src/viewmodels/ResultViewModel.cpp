#include "ResultViewModel.h"
#include "GameSessionService.h"
#include "GameViewModel.h"
#include "SettingsService.h"

namespace snake {

ResultViewModel::ResultViewModel(GameSessionService &session, SettingsService &settings)
    : m_endReason(session.endReason()),
      m_score(session.snapshot().score),
      m_bestScore(settings.highScore(session.difficulty()))
{
}

QString ResultViewModel::resultText() const
{
    switch (m_endReason) {
    case EndReason::WallCollision: return tr("撞到墙壁");
    case EndReason::SelfCollision: return tr("撞到蛇身");
    case EndReason::BoardFilled: return tr("已填满棋盘");
    case EndReason::None: return {};
    }
    return {};
}

void ResultViewModel::restartGame()
{
    if (isActive()) {
        if (auto *game = qobject_cast<GameViewModel *>(parentViewModel()))
            game->restartGame();
    }
}

void ResultViewModel::goHome()
{
    if (isActive()) {
        if (auto *game = qobject_cast<GameViewModel *>(parentViewModel()))
            game->goHome();
    }
}

} // namespace snake
