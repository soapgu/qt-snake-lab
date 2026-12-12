#include "AppBootstrapper.h"
#include "DifficultyViewModel.h"
#include "GameSessionService.h"
#include "QSettingsStore.h"
#include "../support/ManualTickSource.h"
#include "../support/BoardCycle.h"
#include "SettingsService.h"
// moc 只处理测试槽，无需解析 Boost.Ext.DI 模板。
#ifndef Q_MOC_RUN
#include "ApplicationInstanceProvider.h"
#endif

#include <CaliburnMicroQt/ConfirmActionViewModel.h>
#include <CaliburnMicroQt/ViewLocator.h>
#include <QAbstractItemModelTester>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QPointer>
#include <QProcess>
#include <QTemporaryDir>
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

struct RoundInput
{
    const std::vector<snake::Cell> winningCycle = snake::test::boardCycle();
    bool winRound = false;
};

class StartupTests final : public QObject
{
    Q_OBJECT

public:
    snake::GameSessionService *session = nullptr;
    bool restoredHome = false;
    snake::ManualTickSource *clock = nullptr;
    RoundInput *roundInput = nullptr;
    QPointer<snake::DifficultyViewModel> difficulty;
    QPointer<QQuickWindow> window;
    QPointer<QQuickItem> homeView;
    QPointer<snake::ShellViewModel> shell;
    QPointer<snake::HomeViewModel> home;
    std::weak_ptr<IWindowManager> windowService;
    bool shellViewReleasedBeforeModel = false;
    bool homeViewReleasedBeforeModel = false;

private:
    void clickItem(QQuickItem *item)
    {
        const auto center = QPointF(item->width() / 2, item->height() / 2);
        QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, item->mapToScene(center).toPoint());
    }

    void startAndReturn(QQuickItem *host)
    {
        auto *start = homeView->findChild<QQuickItem *>(QStringLiteral("startGameButton"));
        QVERIFY(start && start->isEnabled());
        const auto *originalHome = home.data();
        const auto *originalDifficulty = difficulty.data();
        clickItem(start);
        QTRY_COMPARE(session->state(), snake::SessionState::Running);
        QPointer<snake::GameViewModel> game = qobject_cast<snake::GameViewModel *>(shell->activeItem());
        QVERIFY(game && game->isActive());
        QCOMPARE(game->parentViewModel(), shell.data());
        QCOMPARE(shell->items().size(), 2);
        QTRY_VERIFY(!homeView);
        QPointer<QQuickItem> gameView = host->property("item").value<QQuickItem *>();
        QVERIFY(gameView);
        QCOMPARE(gameView->property("viewModel").value<snake::GameViewModel *>(), game.data());
        auto *pauseButton = gameView->findChild<QQuickItem *>(QStringLiteral("pauseGameButton"));
        auto *overlayHost = gameView->findChild<QQuickItem *>(QStringLiteral("overlayHost"));
        QVERIFY(pauseButton && pauseButton->isEnabled() && overlayHost);
        QVERIFY(!game->activeItem());
        QVERIFY(!overlayHost->property("item").value<QQuickItem *>());
        home->startGame();
        QCOMPARE(shell->items().size(), 2);
        QCOMPARE(shell->activeItem(), game.data());

        auto *boardHost = gameView->findChild<QQuickItem *>(QStringLiteral("boardHost"));
        auto *statusHost = gameView->findChild<QQuickItem *>(QStringLiteral("gameStatusHost"));
        QVERIFY(boardHost && statusHost);
        QPointer<QQuickItem> boardView = boardHost->property("item").value<QQuickItem *>();
        auto *statusView = statusHost->property("item").value<QQuickItem *>();
        QVERIFY(boardView && statusView);
        QTRY_VERIFY_WITH_TIMEOUT(boardView && boardView->hasActiveFocus(), 2000);
        clickItem(pauseButton);
        QCOMPARE(session->state(), snake::SessionState::Paused);
        QPointer<snake::PauseViewModel> pause = qobject_cast<snake::PauseViewModel *>(game->activeItem());
        QVERIFY(pause && pause->isActive());
        QVERIFY(!game->board()->canTurn());
        const auto headBeforePause = session->snapshot().snake.front();
        QVERIFY(!clock->fire());
        auto *pauseView = overlayHost->property("item").value<QQuickItem *>();
        QVERIFY(pauseView);
        QCOMPARE(pauseView->property("viewModel").value<snake::PauseViewModel *>(), pause.data());
        auto *resume = pauseView->findChild<QQuickItem *>(QStringLiteral("resumeGameButton"));
        QVERIFY(resume && resume->isEnabled());
        QTRY_VERIFY_WITH_TIMEOUT(resume->hasActiveFocus(), 2000);
        QTest::keyClick(window, Qt::Key_W);
        QCOMPARE(session->snapshot().snake.front(), headBeforePause);
        QTest::keyClick(window, Qt::Key_Space);
        QTRY_COMPARE(session->state(), snake::SessionState::Running);
        QCOMPARE(shell->activeItem(), game.data());
        QVERIFY(!game->activeItem());
        QTRY_VERIFY(pause.isNull());
        QVERIFY(!overlayHost->property("item").value<QQuickItem *>());
        QVERIFY(clock->armed());
        QTRY_VERIFY_WITH_TIMEOUT(boardView && boardView->hasActiveFocus(), 2000);

        QTest::keyClick(window, Qt::Key_Escape);
        QCOMPARE(session->state(), snake::SessionState::Paused);
        pause = qobject_cast<snake::PauseViewModel *>(game->activeItem());
        QVERIFY(pause && pause->isActive());
        pauseView = overlayHost->property("item").value<QQuickItem *>();
        QVERIFY(pauseView);
        resume = pauseView->findChild<QQuickItem *>(QStringLiteral("resumeGameButton"));
        QVERIFY(resume);
        clickItem(resume);
        QCOMPARE(session->state(), snake::SessionState::Running);
        QVERIFY(!game->activeItem());
        QTRY_VERIFY(pause.isNull());

        QCOMPARE(boardView->property("viewModel").value<snake::BoardViewModel *>(), game->board());
        QCOMPARE(statusView->property("viewModel").value<snake::GameStatusViewModel *>(), game->status());
        QCOMPARE(boardHost->width(), boardHost->height());

        auto *model = game->board()->model();
        QAbstractItemModelTester modelTester(model, QAbstractItemModelTester::FailureReportingMode::QtTest);
        QCOMPARE(model->rowCount(), 400);
        QCOMPARE(model->rowCount(model->index(0)), 0);
        QVERIFY(!model->data({}, snake::BoardCellModel::CellTypeRole).isValid());
        QVERIFY(!model->data(model->index(0), Qt::DisplayRole).isValid());
        const auto typeAt = [model](int x, int y) {
            return model->index(y * 20 + x).data(snake::BoardCellModel::CellTypeRole).toInt();
        };
        using CellType = snake::GameEnumsQml::CellType;
        QCOMPARE(typeAt(10, 10), static_cast<int>(CellType::Head));
        QCOMPARE(typeAt(9, 10), static_cast<int>(CellType::Body));
        QCOMPARE(typeAt(10, 9), static_cast<int>(CellType::Food));

        auto *currentScore = statusView->findChild<QQuickItem *>(QStringLiteral("currentScore"));
        auto *bestScore = statusView->findChild<QQuickItem *>(QStringLiteral("gameBestScore"));
        auto *length = statusView->findChild<QQuickItem *>(QStringLiteral("snakeLength"));
        QVERIFY(currentScore && bestScore && length);
        QCOMPARE(currentScore->property("text").toString(), QStringLiteral("分数 0"));
        QCOMPARE(bestScore->property("text").toString(), QStringLiteral("最高分 20"));
        QCOMPARE(length->property("text").toString(), QStringLiteral("长度 3"));

        QSignalSpy changes(model, &QAbstractItemModel::dataChanged);
        QSignalSpy resets(model, &QAbstractItemModel::modelReset);
        const auto cells = [model] {
            QList<int> values;
            for (int row = 0; row < model->rowCount(); ++row)
                values.append(model->index(row).data(snake::BoardCellModel::CellTypeRole).toInt());
            return values;
        };
        const auto initialCells = cells();
        QTRY_VERIFY_WITH_TIMEOUT(boardView && boardView->hasActiveFocus(), 2000);
        game->board()->turn(999);
        QTest::keyClick(window, Qt::Key_Down, Qt::ShiftModifier);
        QKeyEvent repeat(QEvent::KeyPress, Qt::Key_Down, Qt::NoModifier, QString(), true);
        QCoreApplication::sendEvent(window, &repeat);
        QTest::keyClick(window, Qt::Key_Left);
        QTest::keyClick(window, Qt::Key_Up, Qt::KeypadModifier);
        QTest::keyClick(window, Qt::Key_A);
        QCOMPARE(session->snapshot().direction, snake::Direction::Right);
        QCOMPARE(changes.size(), 0);

        QVERIFY(clock->fire());
        QCOMPARE(session->snapshot().snake.front(), (snake::Cell{10, 9}));
        QCOMPARE(session->snapshot().direction, snake::Direction::Up);
        QCOMPARE(typeAt(10, 9), static_cast<int>(CellType::Head));
        QCOMPARE(typeAt(10, 10), static_cast<int>(CellType::Body));
        QCOMPARE(typeAt(8, 10), static_cast<int>(CellType::Body));
        QCOMPARE(currentScore->property("text").toString(), QStringLiteral("分数 10"));
        QCOMPARE(length->property("text").toString(), QStringLiteral("长度 4"));

        const auto movedCells = cells();
        QList<int> changedRows;
        for (int row = 0; row < model->rowCount(); ++row) {
            if (initialCells[row] != movedCells[row])
                changedRows.append(row);
        }
        QList<int> notifiedRows;
        int previousEnd = -2;
        for (const auto &change : changes) {
            const int first = change[0].value<QModelIndex>().row();
            const int last = change[1].value<QModelIndex>().row();
            QVERIFY(first > previousEnd + 1);
            QCOMPARE(change[2].value<QList<int>>(), QList<int>{snake::BoardCellModel::CellTypeRole});
            for (int row = first; row <= last; ++row)
                notifiedRows.append(row);
            previousEnd = last;
        }
        QCOMPARE(notifiedRows, changedRows);
        QCOMPARE(resets.size(), 0);

        changes.clear();
        model->applySnapshot(session->snapshot());
        QCOMPARE(changes.size(), 0);
        QTest::keyClick(window, Qt::Key_S);
        QTest::keyClick(window, Qt::Key_A);
        QVERIFY(clock->fire());
        QCOMPARE(session->snapshot().snake.front(), (snake::Cell{9, 9}));
        QCOMPARE(typeAt(8, 10), static_cast<int>(CellType::Empty));

        for (int i = 0; session->state() == snake::SessionState::Running && i < 20; ++i)
            QVERIFY(clock->fire());
        QCOMPARE(session->state(), snake::SessionState::GameOver);
        QPointer<snake::ResultViewModel> result = qobject_cast<snake::ResultViewModel *>(game->activeItem());
        QVERIFY(result && result->isActive());
        auto *resultView = overlayHost->property("item").value<QQuickItem *>();
        QVERIFY(resultView);
        QCOMPARE(resultView->property("viewModel").value<snake::ResultViewModel *>(), result.data());
        auto *resultTitle = resultView->findChild<QQuickItem *>(QStringLiteral("resultTitle"));
        auto *resultReason = resultView->findChild<QQuickItem *>(QStringLiteral("resultReason"));
        auto *resultScore = resultView->findChild<QQuickItem *>(QStringLiteral("resultScore"));
        auto *restart = resultView->findChild<QQuickItem *>(QStringLiteral("restartGameButton"));
        QVERIFY(resultTitle && resultReason && resultScore && restart);
        QCOMPARE(resultTitle->property("text").toString(), QStringLiteral("本局结束"));
        QCOMPARE(resultReason->property("text").toString(), QStringLiteral("撞到墙壁"));
        QCOMPARE(resultScore->property("text").toString(), QStringLiteral("本局 10 分 · 最高 20 分"));
        QTRY_VERIFY_WITH_TIMEOUT(restart->hasActiveFocus(), 2000);
        const auto windows = windowService.lock();
        QVERIFY(windows);
        QSignalSpy busyChanges(windows.get(), &IWindowManager::busyChanged);
        clickItem(restart);
        QVERIFY(busyChanges.isEmpty());
        QCOMPARE(session->state(), snake::SessionState::Running);
        QCOMPARE(shell->activeItem(), game.data());
        QCOMPARE(boardHost->property("item").value<QQuickItem *>(), boardView.data());
        QCOMPARE(session->snapshot().score, 0);
        QVERIFY(!game->activeItem());
        QTRY_VERIFY(result.isNull());
        QVERIFY(!overlayHost->property("item").value<QQuickItem *>());
        QTRY_VERIFY_WITH_TIMEOUT(boardView && boardView->hasActiveFocus(), 2000);

        for (int i = 0; session->state() == snake::SessionState::Running && i < 20; ++i)
            QVERIFY(clock->fire());
        QCOMPARE(session->state(), snake::SessionState::GameOver);
        result = qobject_cast<snake::ResultViewModel *>(game->activeItem());
        QVERIFY(result && result->isActive());
        resultView = overlayHost->property("item").value<QQuickItem *>();
        QVERIFY(resultView);
        auto *back = resultView->findChild<QQuickItem *>(QStringLiteral("returnHomeButton"));
        QVERIFY(back && back->isEnabled());

        bool viewReleasedBeforeGame = false;
        QObject releaseCheck;
        connect(gameView, &QObject::destroyed, &releaseCheck,
                [&] { viewReleasedBeforeGame = !game.isNull(); });
        clickItem(back);
        QVERIFY(busyChanges.isEmpty());
        QTRY_COMPARE(session->state(), snake::SessionState::Ready);
        QTRY_VERIFY(!gameView && !game && !result);
        QVERIFY(viewReleasedBeforeGame);
        QVERIFY(!clock->armed());
        QCOMPARE(shell->items().size(), 1);
        QCOMPARE(shell->activeItem(), originalHome);
        QCOMPARE(home->difficulty(), originalDifficulty);
        homeView = host->property("item").value<QQuickItem *>();
        QVERIFY(homeView);
        QCOMPARE(homeView->property("viewModel").value<snake::HomeViewModel *>(), home.data());
    }

    void confirmUnfinishedRound(QQuickItem *host)
    {
        auto *start = homeView->findChild<QQuickItem *>(QStringLiteral("startGameButton"));
        QVERIFY(start);
        clickItem(start);
        QPointer<snake::GameViewModel> game = qobject_cast<snake::GameViewModel *>(shell->activeItem());
        QPointer<QQuickItem> gameView = host->property("item").value<QQuickItem *>();
        QVERIFY(game && gameView);

        const auto windows = windowService.lock();
        QVERIFY(windows);
        auto *restart = gameView->findChild<QQuickItem *>(QStringLiteral("runningRestartGameButton"));
        QVERIFY(restart && restart->isEnabled());
        QVERIFY(clock->fire());
        clickItem(restart);
        QTRY_VERIFY(windows->busy());
        QCOMPARE(session->state(), snake::SessionState::Paused);
        QCOMPARE(session->pauseReason(), snake::PauseReason::Confirmation);
        QVERIFY(!clock->armed());
        auto *dialog = qobject_cast<ConfirmActionViewModel *>(windows->currentDialog());
        QVERIFY(dialog);
        game->restartGame();
        game->goHome();
        game->resumeGame();
        game->board()->turn(static_cast<int>(snake::GameEnumsQml::Direction::Up));
        QCOMPARE(windows->currentDialog(), dialog);
        QCOMPARE(session->state(), snake::SessionState::Paused);

        QQuickWindow *modal = nullptr;
        for (auto *candidate : QGuiApplication::allWindows()) {
            if (candidate->transientParent() == window && candidate->isVisible())
                modal = qobject_cast<QQuickWindow *>(candidate);
        }
        QVERIFY(modal);
        QCOMPARE(modal->modality(), Qt::ApplicationModal);
        auto *cancel = modal->findChild<QQuickItem *>(QStringLiteral("dialogCancel"));
        auto *accept = modal->findChild<QQuickItem *>(QStringLiteral("dialogAccept"));
        QVERIFY(cancel && accept);
        QTRY_VERIFY(cancel->hasActiveFocus());
        QTest::keyClick(modal, Qt::Key_Tab);
        QTRY_VERIFY(accept->hasActiveFocus());
        QTest::keyClick(modal, Qt::Key_Tab);
        QTRY_VERIFY(cancel->hasActiveFocus());
        QTest::keyClick(modal, Qt::Key_Escape);
        QTRY_VERIFY(!windows->busy() && !game->interactionBlocked());
        QCOMPARE(session->state(), snake::SessionState::Paused);
        auto *resume = gameView->findChild<QQuickItem *>(QStringLiteral("resumeGameButton"));
        QVERIFY(resume);
        QTRY_VERIFY_WITH_TIMEOUT(resume->hasActiveFocus(), 2000);

        auto *back = gameView->findChild<QQuickItem *>(QStringLiteral("pausedReturnHomeButton"));
        QVERIFY(back);
        clickItem(back);
        QTRY_VERIFY(windows->busy());
        dialog = qobject_cast<ConfirmActionViewModel *>(windows->currentDialog());
        QVERIFY(dialog);
        dialog->cancel();
        QTRY_VERIFY(!game->interactionBlocked());
        QCOMPARE(session->state(), snake::SessionState::Paused);

        auto *pausedRestart = gameView->findChild<QQuickItem *>(QStringLiteral("pausedRestartGameButton"));
        QVERIFY(pausedRestart);
        clickItem(pausedRestart);
        QTRY_VERIFY(windows->busy());
        dialog = qobject_cast<ConfirmActionViewModel *>(windows->currentDialog());
        QVERIFY(dialog);
        game->deactivate(false);
        QTRY_VERIFY(!windows->busy());
        QCOMPARE(session->state(), snake::SessionState::Paused);
        game->activate();
        QTRY_VERIFY(game->canRequestConfirmation());

        game->restartGame();
        QTRY_VERIFY(windows->busy());
        dialog = qobject_cast<ConfirmActionViewModel *>(windows->currentDialog());
        QVERIFY(dialog);
        dialog->accept();
        QTRY_COMPARE(session->state(), snake::SessionState::Running);
        QCOMPARE(shell->activeItem(), game.data());
        QCOMPARE(session->snapshot().score, 0);
        QCOMPARE(session->snapshot().snake.size(), std::size_t{3});
        QVERIFY(!game->activeItem());
        auto *boardHost = gameView->findChild<QQuickItem *>(QStringLiteral("boardHost"));
        QVERIFY(boardHost);
        auto *boardView = boardHost->property("item").value<QQuickItem *>();
        QVERIFY(boardView);
        QTRY_VERIFY_WITH_TIMEOUT(boardView->hasActiveFocus(), 2000);

        shell->windowDeactivated();
        QCOMPARE(session->state(), snake::SessionState::Paused);
        QCOMPARE(session->pauseReason(), snake::PauseReason::WindowInactive);
        QVERIFY(!clock->armed());
        game->goHome();
        QTRY_VERIFY(windows->busy());
        QCOMPARE(session->pauseReason(), snake::PauseReason::WindowInactive);
        dialog = qobject_cast<ConfirmActionViewModel *>(windows->currentDialog());
        QVERIFY(dialog);
        bool viewReleasedBeforeGame = false;
        QObject releaseCheck;
        connect(gameView, &QObject::destroyed, &releaseCheck,
                [&] { viewReleasedBeforeGame = !game.isNull(); });
        dialog->accept();
        QTRY_COMPARE(session->state(), snake::SessionState::Ready);
        QTRY_VERIFY(!gameView && !game);
        QVERIFY(viewReleasedBeforeGame);
        homeView = host->property("item").value<QQuickItem *>();
        QVERIFY(homeView);
        start = homeView->findChild<QQuickItem *>(QStringLiteral("startGameButton"));
        QVERIFY(start);
        QTRY_VERIFY_WITH_TIMEOUT(start->hasActiveFocus(), 2000);
    }

    void confirmationPresentationFailure()
    {
        auto noOwner = std::make_shared<WindowManager>();
        auto game = std::make_unique<snake::GameViewModel>(
            *session, noOwner, std::make_unique<snake::BoardViewModel>(*session, noOwner),
            snake::IoC::Create<snake::GameStatusViewModel>());
        game->initialize();
        QVERIFY(game->beginSession());
        game->activate();
        game->restartGame();
        QTRY_VERIFY(!game->interactionBlocked());
        QCOMPARE(session->state(), snake::SessionState::Paused);
        QCOMPARE(session->pauseReason(), snake::PauseReason::Confirmation);
        QVERIFY(game->canResumeGame());
        QVERIFY(!clock->armed());
        game->deactivate(true);
        QVERIFY(session->returnHome());
    }

    void winAndReturn(QQuickItem *host)
    {
        roundInput->winRound = true;
        const auto &winningCycle = roundInput->winningCycle;
        auto *start = homeView->findChild<QQuickItem *>(QStringLiteral("startGameButton"));
        QVERIFY(start && start->isEnabled());
        clickItem(start);
        QCOMPARE(session->state(), snake::SessionState::Running);
        auto *game = qobject_cast<snake::GameViewModel *>(shell->activeItem());
        QVERIFY(game);

        for (std::size_t target = 3; target < winningCycle.size(); ++target) {
            const auto snapshot = session->snapshot();
            QCOMPARE(snapshot.food, std::optional<snake::Cell>{winningCycle[target]});
            const auto direction = snake::test::directionTo(snapshot.snake.front(), winningCycle[target]);
            if (snapshot.direction != direction)
                QVERIFY(session->requestDirection(direction));
            QVERIFY(clock->fire());
        }

        QCOMPARE(session->state(), snake::SessionState::Won);
        auto *result = qobject_cast<snake::ResultViewModel *>(game->activeItem());
        QVERIFY(result && result->won());
        QCOMPARE(result->score(), 3970);
        QCOMPARE(result->bestScore(), 3970);
        auto *gameItem = host->property("item").value<QQuickItem *>();
        QVERIFY(gameItem);
        auto *title = gameItem->findChild<QQuickItem *>(QStringLiteral("resultTitle"));
        auto *reason = gameItem->findChild<QQuickItem *>(QStringLiteral("resultReason"));
        auto *back = gameItem->findChild<QQuickItem *>(QStringLiteral("returnHomeButton"));
        QVERIFY(title && reason && back && back->isEnabled());
        QCOMPARE(title->property("text").toString(), QStringLiteral("胜利"));
        QCOMPARE(reason->property("text").toString(), QStringLiteral("已填满棋盘"));
        clickItem(back);
        QCOMPARE(session->state(), snake::SessionState::Ready);
        QCOMPARE(shell->activeItem(), home.data());
        homeView = host->property("item").value<QQuickItem *>();
        QVERIFY(homeView);
    }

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
        QCOMPARE(home->parentViewModel(), shell.data());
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

        difficulty = home->difficulty();
        QVERIFY(difficulty);
        QCOMPARE(difficulty->parent(), home.data());
        QCOMPARE(QQmlEngine::objectOwnership(difficulty), QQmlEngine::CppOwnership);
        QCOMPARE(ViewLocator::viewUrl(difficulty),
                 QUrl(QStringLiteral("qrc:/qt/qml/QtSnakeLab/views/DifficultyView.qml")));
        auto *difficultyHost = homeView->findChild<QQuickItem *>(QStringLiteral("difficultyHost"));
        QVERIFY(difficultyHost);
        QTRY_VERIFY(difficultyHost->property("item").value<QQuickItem *>());
        auto *difficultyView = difficultyHost->property("item").value<QQuickItem *>();
        QCOMPARE(difficultyView->property("viewModel").value<snake::DifficultyViewModel *>(), difficulty.data());
        QCOMPARE(difficultyHost->property("errorString").toString(), QString());

        auto *selector = difficultyView->findChild<QQuickItem *>(QStringLiteral("difficultySelect"));
        auto *score = difficultyView->findChild<QQuickItem *>(QStringLiteral("difficultyBestScore"));
        auto *interval = difficultyView->findChild<QQuickItem *>(QStringLiteral("difficultyInterval"));
        QVERIFY(selector && score && interval);
        QVERIFY(selector->isEnabled());
        QCOMPARE(difficulty->easyBestScore(), restoredHome ? 3970 : 20);
        QCOMPARE(difficulty->normalBestScore(), 40);
        QCOMPARE(difficulty->hardBestScore(), 80);
        if (restoredHome) {
            QCOMPARE(selector->property("currentIndex").toInt(), 0);
            QCOMPARE(score->property("text").toString(), QStringLiteral("最高分 3970"));
            QCOMPARE(session->difficulty(), snake::Difficulty::Easy);
        } else {
            QCOMPARE(selector->property("currentIndex").toInt(), 2);
            QCOMPARE(score->property("text").toString(), QStringLiteral("最高分 80"));
            difficulty->selectDifficulty(-1);
            difficulty->selectDifficulty(3);
            QCOMPARE(session->difficulty(), snake::Difficulty::Hard);
            selector->forceActiveFocus();
            QTest::keyClick(window, Qt::Key_Up);
            QTRY_COMPARE(selector->property("currentIndex").toInt(), 1);
            QCOMPARE(score->property("text").toString(), QStringLiteral("最高分 40"));
            QTest::keyClick(window, Qt::Key_Up);
            QTRY_COMPARE(selector->property("currentIndex").toInt(), 0);
            QCOMPARE(score->property("text").toString(), QStringLiteral("最高分 20"));
            QCOMPARE(interval->property("text").toString(), QStringLiteral("每步 240 毫秒"));
            QCOMPARE(session->difficulty(), snake::Difficulty::Easy);
            QCOMPARE(session->state(), snake::SessionState::Ready);
        }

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

        if (!restoredHome) {
            if (!offscreen) {
                window->requestActivate();
                QVERIFY(QTest::qWaitForWindowActive(window, 2000));
            }
            auto *start = homeView->findChild<QQuickItem *>(QStringLiteral("startGameButton"));
            QVERIFY(start && start->isEnabled());
            clickItem(start);
            QCOMPARE(session->state(), snake::SessionState::Ready);
            QCOMPARE(shell->activeItem(), home.data());
            QCOMPARE(shell->items().size(), 1);
            QVERIFY(!clock->armed());
            QVERIFY(start->isEnabled());

            startAndReturn(host);
            if (QTest::currentTestFailed())
                return;
            startAndReturn(host);
            if (QTest::currentTestFailed())
                return;
            confirmUnfinishedRound(host);
            if (QTest::currentTestFailed())
                return;
            confirmationPresentationFailure();
            if (QTest::currentTestFailed())
                return;
            winAndReturn(host);
            if (QTest::currentTestFailed())
                return;
        }

        connect(window, &QObject::destroyed, this, [this] {
            shellViewReleasedBeforeModel = !shell.isNull();
        });
        connect(homeView, &QObject::destroyed, this, [this] {
            homeViewReleasedBeforeModel = !home.isNull();
        });

        auto *closeButton = window->findChild<QQuickItem *>(QStringLiteral("closeButton"));
        QVERIFY(closeButton);
        QVERIFY(closeButton->isVisible());
        clickItem(closeButton);
        QTRY_VERIFY(!window || !window->isVisible());
    }
};

class TestBootstrapper final : public snake::AppBootstrapper
{
public:
    TestBootstrapper(QGuiApplication &app, snake::GameSessionService &session,
                     snake::SettingsService &settings, snake::ManualTickSource &clock,
                     bool missingRootView, bool restoredHome)
        : AppBootstrapper(app, session, settings), m_missingRootView(missingRootView)
    {
        tests.session = &session;
        tests.clock = &clock;
        tests.restoredHome = restoredHome;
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
    const auto arguments = app.arguments();
    const bool restoredHome = arguments.size() == 3 && arguments[1] == QStringLiteral("--restored-home");
    QTemporaryDir directory;
    if (!directory.isValid())
        return 1;
    const QString path = restoredHome ? arguments[2] : directory.filePath(QStringLiteral("settings.ini"));
    snake::QSettingsStore store(path);
    if (!restoredHome && !missingRootView
        && !store.save({snake::Difficulty::Hard, {20, 40, 80}})) {
        return 1;
    }
    snake::SettingsService settings(store);
    settings.load();
    snake::ManualTickSource clock;
    RoundInput roundInput;
    snake::GameSessionService session(settings, clock, snake::SnakeGame(
        [&roundInput, failOpening = !missingRootView && !restoredHome,
         target = std::size_t{3}](std::size_t count) mutable -> std::size_t {
            if (failOpening) {
                failOpening = false;
                return count;
            }
            if (roundInput.winRound)
                return snake::test::freeIndex(roundInput.winningCycle, target++);
            return 190;
        }));
    TestBootstrapper bootstrapper(app, session, settings, clock, missingRootView, restoredHome);
    bootstrapper.tests.roundInput = &roundInput;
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
    if (tests.window || tests.homeView || tests.shell || tests.home || tests.difficulty
            || !tests.shellViewReleasedBeforeModel || !tests.homeViewReleasedBeforeModel
            || !tests.windowService.expired() || !iocUnbound()) {
        qCritical("关闭后 View 和 VM 的释放顺序、窗口服务寿命或 IoC 解绑不符合预期");
        return 1;
    }
    if (restoredHome)
        return 0;

    QProcess restart;
    restart.setProcessChannelMode(QProcess::ForwardedChannels);
    restart.start(app.applicationFilePath(), {QStringLiteral("--restored-home"), path});
    if (!restart.waitForStarted(3000) || !restart.waitForFinished(10000)
        || restart.exitStatus() != QProcess::NormalExit) {
        qCritical("无法通过新进程验证首页设置恢复");
        return 1;
    }
    return restart.exitCode();
}

#include "TestFrameworkIntegration.moc"
