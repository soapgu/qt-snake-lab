#pragma once

#include "GameViewModel.h"
#include "HomeViewModel.h"

#include <CaliburnMicroQt/Conductor.h>
#include <QPointer>
#include <memory>

namespace snake {

// 模板层没有独立的元对象，moc 需要识别实际提供继承属性的基类。
#ifdef Q_MOC_RUN
class ShellViewModel final : public ConductorCollectionOneActiveBase
#else
class ShellViewModel final : public Conductor<ScreenViewModel>::Collection::OneActive
#endif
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
