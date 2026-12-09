#pragma once

#include <CaliburnMicroQt/BootstrapperBase.h>

namespace snake {

class GameSessionService;
class SettingsService;

class AppBootstrapper : public BootstrapperBase
{
public:
    AppBootstrapper(QGuiApplication &app, GameSessionService &session, SettingsService &settings);

protected:
    bool configure() override;
    void onStartup() override;

private:
    GameSessionService &m_session;
    SettingsService &m_settings;
};

} // namespace snake
