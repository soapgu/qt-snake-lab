#include "AppBootstrapper.h"
// moc 只处理测试槽，无需解析 Boost.Ext.DI 模板。
#ifndef Q_MOC_RUN
#include "ApplicationInstanceProvider.h"
#endif

#include <CaliburnMicroQt/ViewLocator.h>
#include <QGuiApplication>
#include <QPointer>
#include <QQmlEngine>
#include <QQmlExtensionPlugin>
#include <QQuickItem>
#include <QQuickWindow>
#include <QTimer>
#include <QtTest>

Q_IMPORT_QML_PLUGIN(CaliburnMicroQtPlugin)
Q_IMPORT_QML_PLUGIN(QtSnakeLabModulePlugin)

namespace {

bool iocUnbound()
{
    try {
        (void)snake::IoC::Get<IWindowManager>();
    } catch (const InstanceError &error) {
        return error.code() == InstanceErrorCode::CreationFailed;
    }
    return false;
}

class StartupTests final : public QObject
{
    Q_OBJECT

public:
    QPointer<QQuickWindow> window;
    QPointer<QQuickItem> homeView;
    QPointer<snake::ShellViewModel> shell;
    QPointer<snake::HomeViewModel> home;
    std::weak_ptr<IWindowManager> windowService;
    bool shellViewReleasedBeforeModel = false;
    bool homeViewReleasedBeforeModel = false;

private slots:
    void startupAndClose()
    {
        for (auto *candidate : QGuiApplication::allWindows()) {
            if (candidate->objectName() == QStringLiteral("snakeShell")) {
                window = qobject_cast<QQuickWindow *>(candidate);
                break;
            }
        }

        QVERIFY(window);
        QVERIFY(window->isVisible());
        shell = window->property("viewModel").value<snake::ShellViewModel *>();
        QVERIFY(shell);
        QVERIFY(shell->isInitialized() && shell->isActive());
        QVERIFY(!shell->parent());
        QCOMPARE(shell->items().size(), 1);

        home = qobject_cast<snake::HomeViewModel *>(shell->activeItem());
        QVERIFY(home);
        QVERIFY(home->isInitialized() && home->isActive());
        QCOMPARE(QQmlEngine::objectOwnership(shell), QQmlEngine::CppOwnership);
        QCOMPARE(QQmlEngine::objectOwnership(home), QQmlEngine::CppOwnership);
        QCOMPARE(ViewLocator::viewUrl(shell), QUrl(QStringLiteral("qrc:/qt/qml/QtSnakeLab/views/ShellView.qml")));
        QCOMPARE(ViewLocator::viewUrl(home), QUrl(QStringLiteral("qrc:/qt/qml/QtSnakeLab/views/HomeView.qml")));

        const auto windows = snake::IoC::Get<IWindowManager>();
        windowService = windows;
        QCOMPARE(home->windowManager(), windows.get());
        QCOMPARE(windows->windowFor(shell), window.data());

        auto *host = window->findChild<QQuickItem *>(QStringLiteral("homeHost"));
        QVERIFY(host);
        QTRY_VERIFY(host->property("item").value<QQuickItem *>());
        homeView = host->property("item").value<QQuickItem *>();
        QCOMPARE(homeView->property("viewModel").value<snake::HomeViewModel *>(), home.data());
        QCOMPARE(host->property("errorString").toString(), QString());
        auto *title = homeView->findChild<QQuickItem *>(QStringLiteral("homeTitle"));
        QVERIFY(title);
        QCOMPARE(title->property("text").toString(), QStringLiteral("贪吃蛇"));

        const bool offscreen = QGuiApplication::platformName() == QStringLiteral("offscreen");
        if (offscreen) {
            QCOMPARE(window->size(), QSize(1280, 800));
        } else {
            QVERIFY(QTest::qWaitForWindowExposed(window));
            // 原生窗口管理器可以按屏幕可用区域缩小初始窗口。
            QVERIFY(window->width() >= 800 && window->height() >= 600);
            QVERIFY(!window->grabWindow().isNull());
        }

        QCOMPARE(window->minimumSize(), QSize(800, 600));
        window->resize(800, 600);
        QTRY_COMPARE(window->size(), QSize(800, 600));
        QTRY_COMPARE(homeView->width(), 800.0);
        if (!offscreen)
            QVERIFY(!window->grabWindow().isNull());

        connect(window, &QObject::destroyed, this, [this] {
            shellViewReleasedBeforeModel = !shell.isNull();
        });
        connect(homeView, &QObject::destroyed, this, [this] {
            homeViewReleasedBeforeModel = !home.isNull();
        });

        auto *closeButton = window->findChild<QQuickItem *>(QStringLiteral("closeButton"));
        QVERIFY(closeButton);
        QVERIFY(closeButton->isVisible());
        const auto center = QPointF(closeButton->width() / 2, closeButton->height() / 2);
        QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, closeButton->mapToScene(center).toPoint());
        QTRY_VERIFY(!window || !window->isVisible());
    }
};

class TestBootstrapper final : public snake::AppBootstrapper
{
public:
    TestBootstrapper(QGuiApplication &app, bool missingRootView)
        : AppBootstrapper(app), m_missingRootView(missingRootView)
    {
    }

    StartupTests tests;
    std::weak_ptr<IWindowManager> failureWindowService;
    bool iocWasBoundOnStartup = false;

protected:
    bool configure() override
    {
        return AppBootstrapper::configure()
            && (!m_missingRootView || ViewLocator::registerView<snake::ShellViewModel>(
                QUrl(QStringLiteral("qrc:/qt/qml/QtSnakeLab/views/MissingRootView.qml"))));
    }

    void onStartup() override
    {
        if (m_missingRootView) {
            const auto windows = snake::IoC::Get<IWindowManager>();
            failureWindowService = windows;
            iocWasBoundOnStartup = bool(windows);
        }

        AppBootstrapper::onStartup();
        if (!m_missingRootView) {
            QTimer::singleShot(0, this, [this] {
                const int result = QTest::qExec(&tests);
                if (result != 0)
                    QCoreApplication::exit(result);
            });
        }
    }

private:
    bool m_missingRootView;
};

} // namespace

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    const bool missingRootView = app.arguments().contains(QStringLiteral("--missing-root-view"));
    TestBootstrapper bootstrapper(app, missingRootView);
    QTimer::singleShot(15000, &app, [] { QCoreApplication::exit(2); });
    const int result = bootstrapper.run();

    if (missingRootView) {
        if (result == 1 && bootstrapper.iocWasBoundOnStartup
                && bootstrapper.failureWindowService.expired() && iocUnbound()
                && QGuiApplication::allWindows().isEmpty()) {
            return 0;
        }
        qCritical("根视图启动失败后未按预期退出或释放资源");
        return 1;
    }

    if (result != 0)
        return result;

    const auto &tests = bootstrapper.tests;
    if (!tests.window && !tests.homeView && !tests.shell && !tests.home
            && tests.shellViewReleasedBeforeModel && tests.homeViewReleasedBeforeModel
            && tests.windowService.expired() && iocUnbound()) {
        return 0;
    }
    qCritical("关闭后 View 和 VM 的释放顺序、窗口服务寿命或 IoC 解绑不符合预期");
    return 1;
}

#include "TestFrameworkIntegration.moc"
