#include "AppBootstrapper.h"
#include "ApplicationInstanceProvider.h"

#include <CaliburnMicroQt/ViewLocator.h>
#include <QQuickStyle>

namespace snake {

AppBootstrapper::AppBootstrapper(QGuiApplication &app, GameSessionService &session, SettingsService &settings)
    : BootstrapperBase(app), m_session(session), m_settings(settings)
{
}

bool AppBootstrapper::configure()
{
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    return ViewLocator::addSearchRoot({
               QUrl(QStringLiteral("qrc:/qt/qml/QtSnakeLab/")), QStringLiteral("snake")})
        && setInstanceProvider(makeApplicationProvider(m_session, m_settings))
        && registerRootFactory<ShellViewModel>([](std::shared_ptr<IWindowManager>) {
               return IoC::Create<ShellViewModel>();
           });
}

void AppBootstrapper::onStartup()
{
    (void)displayRootViewFor<ShellViewModel>();
}

} // namespace snake
