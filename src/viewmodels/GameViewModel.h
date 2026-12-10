#pragma once

#include "GameSessionTypes.h"

#include <CaliburnMicroQt/Conductor.h>
#include <QString>
#include <memory>

class IWindowManager;

namespace snake {

class GameSessionService;
class ShellViewModel;

class GameViewModel final : public Conductor<ScreenViewModel>::Collection::OneActive
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("由应用装配层创建")
    Q_PROPERTY(QString statusText READ statusText NOTIFY statusTextChanged)
    Q_PROPERTY(bool canGoHome READ canGoHome NOTIFY canGoHomeChanged)

public:
    GameViewModel(GameSessionService &session, std::shared_ptr<IWindowManager> windows);

    bool beginSession();
    QString statusText() const;
    bool canGoHome() const;
    Q_INVOKABLE void goHome();

signals:
    void statusTextChanged();
    void canGoHomeChanged();

private:
    friend class ShellViewModel;
    void cancelOpening();

    GameSessionService &m_session;
    std::shared_ptr<IWindowManager> m_windows;
    SessionState m_state;
};

} // namespace snake
