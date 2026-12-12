#pragma once

#include "GameViewModel.h"
#include "HomeViewModel.h"

#include <CaliburnMicroQt/Conductor.h>
#include <QPointer>
#include <memory>

namespace snake {

class ShellViewModel final : public Conductor<ScreenViewModel>::Collection::OneActive
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("由应用装配层创建")

public:
    explicit ShellViewModel(std::unique_ptr<HomeViewModel> home);

    Q_INVOKABLE void closeWindow() { tryClose(); }

    Q_INVOKABLE void windowDeactivated();

    void startGame();
    void returnFromGame(GameViewModel *game);

private:
    void showHomeAndCloseGame(GameViewModel *game);

    HomeViewModel *m_home;
    QPointer<GameViewModel> m_game;
    bool m_starting = false;
};

} // namespace snake
