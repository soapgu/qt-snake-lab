#include "AppBootstrapper.h"
#include "GameSessionService.h"
#include "QSettingsStore.h"
#include "QtTickSource.h"
#include "SettingsService.h"

#include <QGuiApplication>
#include <QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(CaliburnMicroQtPlugin)
Q_IMPORT_QML_PLUGIN(QtSnakeLabModulePlugin)

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("soapgu"));
    app.setApplicationName(QStringLiteral("QtSnakeLab"));

    snake::QSettingsStore store;
    snake::SettingsService settings(store);
    settings.load();
    snake::QtTickSource clock;
    snake::GameSessionService session(settings, clock);

    snake::AppBootstrapper bootstrapper(app, session, settings);
    return bootstrapper.run();
}
