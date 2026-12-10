#pragma once

#include "DifficultyViewModel.h"

#include <CaliburnMicroQt/ScreenViewModel.h>
#include <memory>

class IWindowManager;

namespace snake {

class GameSessionService;

class HomeViewModel final : public ScreenViewModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("由应用装配层创建")
    Q_PROPERTY(snake::DifficultyViewModel *difficulty READ difficulty CONSTANT)
    Q_PROPERTY(bool canStartGame READ canStartGame NOTIFY canStartGameChanged)

public:
    HomeViewModel(GameSessionService &session, std::shared_ptr<IWindowManager> windows,
                  std::unique_ptr<DifficultyViewModel> difficulty);

    DifficultyViewModel *difficulty() const { return m_difficulty; }
    IWindowManager *windowManager() const { return m_windows.get(); }

    bool canStartGame() const;
    Q_INVOKABLE void startGame();

signals:
    void canStartGameChanged();

protected:
    void onActivate() override;
    void onDeactivate(bool close) override;

private:
    void updateCanStartGame();

    GameSessionService &m_session;
    std::shared_ptr<IWindowManager> m_windows;
    DifficultyViewModel *m_difficulty;
    bool m_canStartGame = false;
};

} // namespace snake
