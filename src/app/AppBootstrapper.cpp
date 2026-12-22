#include "AppBootstrapper.h"
#include "ApplicationInstanceProvider.h"

#include <CaliburnMicroQt/ViewLocator.h>
#include <QQuickStyle>

namespace snake {

ApplicationInjector makeApplicationInjector(GameSessionService &session, SettingsService &settings)
{
    std::shared_ptr<IWindowManager> windows = std::make_shared<WindowManager>();
    return boost::di::make_injector(
        boost::di::bind<GameSessionService>.to(session),
        boost::di::bind<SettingsService>.to(settings),
        boost::di::bind<IWindowManager>.to(std::move(windows)));
}

AppBootstrapper::AppBootstrapper(QGuiApplication &app, GameSessionService &session, SettingsService &settings)
    : BootstrapperBase(app), m_session(session), m_settings(settings)
{
}

bool AppBootstrapper::configure()
{
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    return ViewLocator::addSearchRoot({
               QUrl(QStringLiteral("qrc:/qt/qml/QtSnakeLab/")), QStringLiteral("snake")})
        && IoCAdapter::Configure(*this, m_session, m_settings)
        && registerRootFactory<ShellViewModel>([] {
               return IoC::Create<ShellViewModel>();
           });
}

void AppBootstrapper::onStartup()
{
    (void)displayRootViewFor<ShellViewModel>();
}

} // namespace snake
