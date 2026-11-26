#include "AppBootstrapper.h"

#include <QGuiApplication>
#include <QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(CaliburnMicroQtPlugin)
Q_IMPORT_QML_PLUGIN(QtSnakeLabModulePlugin)

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("soapgu"));
    app.setApplicationName(QStringLiteral("QtSnakeLab"));

    snake::AppBootstrapper bootstrapper(app);
    return bootstrapper.run();
}
