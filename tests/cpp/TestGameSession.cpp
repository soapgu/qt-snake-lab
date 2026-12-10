#include "GameSessionService.h"
#include "../support/BoardCycle.h"
#include "QtTickSource.h"
#include "SettingsService.h"
#include "../support/ManualTickSource.h"
#include "../support/MemorySettingsStore.h"

#include <QtTest>
#include <stdexcept>
#include <utility>

using namespace snake;

namespace {

struct Dependencies
{
    MemorySettingsStore store;
    SettingsService settings{store};
    ManualTickSource clock;

    Dependencies() { settings.load(); }
};

SnakeGame gameWithFirstFoodAhead()
{
    return SnakeGame([first = true](std::size_t) mutable {
        if (!first)
            return 0;
        first = false;
        return 208;
    });
}

} // namespace

class TestGameSession : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        qRegisterMetaType<Difficulty>();
    }

    void readyAndDifficulty()
    {
        Dependencies deps;
        GameSessionService session(deps.settings, deps.clock);
        QSignalSpy states(&session, &GameSessionService::stateChanged);
        QSignalSpy snapshots(&session, &GameSessionService::snapshotChanged);
        QSignalSpy selections(&deps.settings, &SettingsService::selectedDifficultyChanged);
        QCOMPARE(session.state(), SessionState::Ready);
        QCOMPARE(session.difficulty(), Difficulty::Normal);
        QCOMPARE(session.intervalMs(), 160);
        QCOMPARE(session.endReason(), EndReason::None);
        QCOMPARE(session.pauseReason(), PauseReason::None);
        QVERIFY(session.snapshot().snake.empty());
        QVERIFY(!deps.clock.armed());

        QVERIFY(!session.pause(PauseReason::User));
        QVERIFY(!session.resume());
        QVERIFY(!session.restart());
        QVERIFY(!session.returnHome());
        QVERIFY(!session.requestDirection(Direction::Up));
        QVERIFY(!session.selectDifficulty(static_cast<Difficulty>(9)));
        QCOMPARE(deps.store.saveCalls, 0);
        QCOMPARE(states.count(), 0);
        QCOMPARE(snapshots.count(), 0);
        QCOMPARE(selections.count(), 0);

        deps.store.saveSucceeds = false;
        QVERIFY(session.selectDifficulty(Difficulty::Easy));
        QCOMPARE(session.intervalMs(), 240);
        QVERIFY(session.selectDifficulty(Difficulty::Easy));
        QCOMPARE(states.count(), 0);
        QCOMPARE(snapshots.count(), 0);
        QCOMPARE(selections.count(), 1);
        QCOMPARE(deps.store.saveCalls, 2);

        QVERIFY(session.start());
        QCOMPARE(session.state(), SessionState::Running);
        QCOMPARE(deps.clock.delayMs(), 240);
        QCOMPARE(states.count(), 1);
        QCOMPARE(snapshots.count(), 1);
        QVERIFY(!session.start());
        QVERIFY(!session.selectDifficulty(Difficulty::Hard));
        QVERIFY(!session.resume());
        QVERIFY(!session.restart());
        QVERIFY(!session.returnHome());
        QVERIFY(!session.pause(PauseReason::None));
        QVERIFY(!session.pause(static_cast<PauseReason>(9)));
        QCOMPARE(states.count(), 1);
        QCOMPARE(snapshots.count(), 1);

        deps.store.saveSucceeds = true;
        QVERIFY(deps.settings.setSelectedDifficulty(Difficulty::Hard));
        QCOMPARE(session.difficulty(), Difficulty::Easy);
        QCOMPARE(session.intervalMs(), 240);
        QVERIFY(session.pause(PauseReason::User));
        QVERIFY(session.restart());
        QCOMPARE(session.difficulty(), Difficulty::Hard);
        QCOMPARE(deps.clock.delayMs(), 100);
        QCOMPARE(states.count(), 3);
        QCOMPARE(snapshots.count(), 2);
    }

    void pausePreservesTurnAndResumeReplacesTick()
    {
        Dependencies deps;
        GameSessionService session(deps.settings, deps.clock,
                                   SnakeGame([](std::size_t) { return 0; }));
        QVERIFY(session.start());
        QSignalSpy states(&session, &GameSessionService::stateChanged);
        QSignalSpy snapshots(&session, &GameSessionService::snapshotChanged);
        QSignalSpy pauses(&session, &GameSessionService::paused);
        QSignalSpy finishes(&session, &GameSessionService::finished);
        const auto oldTick = deps.clock.generation();
        QVERIFY(!session.requestDirection(Direction::Left));
        QVERIFY(session.requestDirection(Direction::Up));
        QVERIFY(!session.requestDirection(Direction::Down));
        QCOMPARE(session.snapshot().direction, Direction::Right);
        QCOMPARE(deps.clock.generation(), oldTick);
        QCOMPARE(states.count(), 0);
        QCOMPARE(snapshots.count(), 0);
        QCOMPARE(pauses.count(), 0);

        QVERIFY(session.pause(PauseReason::WindowInactive));
        QCOMPARE(session.state(), SessionState::Paused);
        QCOMPARE(session.pauseReason(), PauseReason::WindowInactive);
        QVERIFY(!session.pause(PauseReason::Confirmation));
        QVERIFY(!session.requestDirection(Direction::Down));
        QVERIFY(!deps.clock.armed());
        QVERIFY(!deps.clock.fire(oldTick));
        QCOMPARE(session.snapshot().snake.front(), (Cell{10, 10}));

        QCOMPARE(states.count(), 1);
        QCOMPARE(snapshots.count(), 0);
        QCOMPARE(pauses.count(), 1);

        QVERIFY(session.resume());
        QCOMPARE(states.count(), 2);
        QCOMPARE(snapshots.count(), 0);
        QCOMPARE(session.pauseReason(), PauseReason::None);
        QCOMPARE(deps.clock.delayMs(), 160);
        QVERIFY(!deps.clock.fire(oldTick));
        QVERIFY(deps.clock.fire());
        QCOMPARE(session.snapshot().snake.front(), (Cell{10, 9}));
        QCOMPARE(session.snapshot().direction, Direction::Up);
        QVERIFY(deps.clock.armed());
        QCOMPARE(states.count(), 2);
        QCOMPARE(snapshots.count(), 1);
        QCOMPARE(pauses.count(), 1);
        QCOMPARE(finishes.count(), 0);
    }

    void abandoningAndDestructionDoNotSettle()
    {
        Dependencies deps;
        {
            GameSessionService session(deps.settings, deps.clock, gameWithFirstFoodAhead());
            QVERIFY(session.start());
            QVERIFY(deps.clock.fire());
            QCOMPARE(session.snapshot().score, 10);
            QVERIFY(session.pause(PauseReason::Confirmation));
            QVERIFY(session.restart());
            QCOMPARE(session.snapshot().score, 0);
            QCOMPARE(session.pauseReason(), PauseReason::None);
            QVERIFY(deps.clock.armed());
            QVERIFY(session.pause(PauseReason::User));
            QVERIFY(session.returnHome());
            QCOMPARE(session.state(), SessionState::Ready);
            QCOMPARE(session.pauseReason(), PauseReason::None);
            QCOMPARE(session.endReason(), EndReason::None);
            QVERIFY(session.snapshot().snake.empty());
            QVERIFY(!deps.clock.armed());
            QVERIFY(session.start());
        }
        QVERIFY(!deps.clock.armed());
        QCOMPARE(deps.store.saveCalls, 0);
        QCOMPARE(deps.settings.highScore(Difficulty::Normal), 0);
    }

    void wallCollisionSettlesOnceEvenWhenSaveFails()
    {
        Dependencies deps;
        deps.store.saveSucceeds = false;
        GameSessionService session(deps.settings, deps.clock, gameWithFirstFoodAhead());
        bool observedScore = false;
        QSignalSpy finishes(&session, &GameSessionService::finished);
        connect(&deps.settings, &SettingsService::highScoreChanged, this, [&](Difficulty difficulty) {
            observedScore = true;
            QCOMPARE(difficulty, Difficulty::Normal);
            QCOMPARE(session.state(), SessionState::GameOver);
            QCOMPARE(session.endReason(), EndReason::WallCollision);
            QVERIFY(!deps.clock.armed());
        });
        connect(&session, &GameSessionService::finished, this, [&] {
            QCOMPARE(session.state(), SessionState::GameOver);
            QCOMPARE(session.snapshot().score, 10);
            QVERIFY(observedScore);
            QCOMPARE(deps.settings.highScore(Difficulty::Normal), 10);
        });

        QVERIFY(session.start());
        for (int i = 0; i < 10; ++i)
            QVERIFY(deps.clock.fire());

        QCOMPARE(finishes.count(), 1);
        QCOMPARE(session.state(), SessionState::GameOver);
        QCOMPARE(session.snapshot().snake.front(), (Cell{19, 10}));
        QCOMPARE(session.snapshot().score, 10);
        QCOMPARE(deps.store.saveCalls, 1);
        QVERIFY(!deps.clock.fire());
        emit deps.clock.timeout();
        QCOMPARE(finishes.count(), 1);
        QCOMPARE(deps.store.saveCalls, 1);
        QVERIFY(!session.requestDirection(Direction::Up));
        QVERIFY(!session.pause(PauseReason::User));
        QVERIFY(session.restart());
        QCOMPARE(session.state(), SessionState::Running);
        QCOMPARE(session.endReason(), EndReason::None);
        QCOMPARE(session.snapshot().score, 0);
        QCOMPARE(deps.store.saveCalls, 1);
    }

    void fullBoardSettlesOnce()
    {
        Dependencies deps;
        const auto cycle = snake::test::boardCycle();
        std::size_t index = 3;
        SnakeGame game([&](std::size_t) { return snake::test::freeIndex(cycle, index++); });
        GameSessionService session(deps.settings, deps.clock, std::move(game));
        QVERIFY(session.selectDifficulty(Difficulty::Hard));
        QSignalSpy scores(&deps.settings, &SettingsService::highScoreChanged);
        QSignalSpy states(&session, &GameSessionService::stateChanged);
        QSignalSpy snapshots(&session, &GameSessionService::snapshotChanged);
        QSignalSpy finishes(&session, &GameSessionService::finished);
        QVERIFY(session.start());

        for (std::size_t target = 3; target < cycle.size(); ++target) {
            const auto state = session.snapshot();
            QCOMPARE(state.food, std::optional<Cell>{cycle[target]});
            const auto direction = snake::test::directionTo(state.snake.front(), cycle[target]);
            if (state.direction != direction)
                QVERIFY(session.requestDirection(direction));
            QVERIFY(deps.clock.fire());
        }

        QCOMPARE(session.state(), SessionState::Won);
        QCOMPARE(session.endReason(), EndReason::BoardFilled);
        QCOMPARE(session.snapshot().score, 3970);
        QCOMPARE(index, cycle.size());
        QCOMPARE(deps.settings.highScore(Difficulty::Hard), 3970);
        QCOMPARE(scores.count(), 1);
        QCOMPARE(deps.store.saveCalls, 2);
        QVERIFY(!deps.clock.armed());
        emit deps.clock.timeout();
        QCOMPARE(scores.count(), 1);
        QCOMPARE(deps.store.saveCalls, 2);
        QCOMPARE(finishes.count(), 1);
        QCOMPARE(states.count(), 2);
        QCOMPARE(snapshots.count(), static_cast<int>(cycle.size() - 2));
        QVERIFY(session.returnHome());
        QCOMPARE(states.count(), 3);
        QCOMPARE(snapshots.count(), static_cast<int>(cycle.size() - 1));
        QCOMPARE(session.state(), SessionState::Ready);
    }

    void randomFailurePreservesGameAndRetriesTick()
    {
        Dependencies deps;
        bool randomFails = true;
        SnakeGame game([&](std::size_t) -> std::size_t {
            if (randomFails)
                throw std::runtime_error("随机源失败");
            return 190;
        });
        GameSessionService session(deps.settings, deps.clock, std::move(game));
        QSignalSpy states(&session, &GameSessionService::stateChanged);
        QSignalSpy snapshots(&session, &GameSessionService::snapshotChanged);

        QVERIFY(!session.start());
        QCOMPARE(session.state(), SessionState::Ready);
        QVERIFY(session.snapshot().snake.empty());
        QVERIFY(!deps.clock.armed());
        QCOMPARE(states.count(), 0);
        QCOMPARE(snapshots.count(), 0);

        randomFails = false;
        QVERIFY(session.start());
        QVERIFY(session.requestDirection(Direction::Up));
        const auto before = session.snapshot();

        randomFails = true;
        const auto tick = deps.clock.generation();
        QVERIFY(deps.clock.fire(tick));
        QVERIFY(deps.clock.armed());
        QCOMPARE(deps.clock.delayMs(), 160);
        QVERIFY(!deps.clock.fire(tick));
        QCOMPARE(session.snapshot().snake, before.snake);
        QCOMPARE(session.snapshot().food, before.food);
        QCOMPARE(session.snapshot().score, 0);
        QCOMPARE(states.count(), 1);
        QCOMPARE(snapshots.count(), 1);

        QVERIFY(session.pause(PauseReason::User));
        QVERIFY(!session.restart());
        QCOMPARE(session.state(), SessionState::Paused);
        QCOMPARE(session.snapshot().snake, before.snake);
        randomFails = false;
        QVERIFY(session.resume());
        QVERIFY(deps.clock.fire());
        QCOMPARE(session.snapshot().direction, Direction::Up);
        QCOMPARE(session.snapshot().score, 10);
    }

    void qtTimerCancelsReplacesAndFiresOnce()
    {
        QtTickSource clock;
        QSignalSpy timeouts(&clock, &ITickSource::timeout);
        connect(&clock, &ITickSource::timeout, this, [&] { QVERIFY(!clock.armed()); });

        clock.arm(0);
        QVERIFY(!clock.armed());
        clock.arm(1);
        clock.disarm();
        clock.disarm();
        QVERIFY(!timeouts.wait(30));
        QVERIFY(!clock.armed());

        clock.arm(1);
        clock.arm(10000);
        QVERIFY(!timeouts.wait(30));
        QVERIFY(clock.armed());

        clock.arm(1);
        QTRY_COMPARE(timeouts.count(), 1);
        QVERIFY(!clock.armed());
        QVERIFY(!timeouts.wait(30));
        QCOMPARE(timeouts.count(), 1);
    }
};

QTEST_GUILESS_MAIN(TestGameSession)
#include "TestGameSession.moc"
