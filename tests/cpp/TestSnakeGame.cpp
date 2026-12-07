#include "SnakeGame.h"
#include "../support/SnakeGameTestAccess.h"

#include <QtTest>
#include <algorithm>
#include <stdexcept>
#include <utility>

using namespace snake;

namespace {

std::size_t firstFreeCell(std::size_t)
{
    return 0;
}

void compareSnapshots(const GameSnapshot &actual, const GameSnapshot &expected)
{
    QCOMPARE(actual.width, expected.width);
    QCOMPARE(actual.height, expected.height);
    QCOMPARE(actual.snake, expected.snake);
    QCOMPARE(actual.direction, expected.direction);
    QCOMPARE(actual.food, expected.food);
    QCOMPARE(actual.score, expected.score);
    QCOMPARE(actual.endReason, expected.endReason);
}

void verifyTerminal(SnakeGame &game)
{
    const auto terminal = game.snapshot();
    QVERIFY(!game.requestDirection(Direction::Down));
    for (int i = 0; i < 2; ++i) {
        const auto result = game.step();
        QCOMPARE(result.outcome, StepOutcome::NoChange);
        QCOMPARE(result.endReason, terminal.endReason);
        compareSnapshots(game.snapshot(), terminal);
    }
}

} // namespace

class TestSnakeGame : public QObject
{
    Q_OBJECT

private slots:
    void defaultRandomChoosesFreeCell()
    {
        SnakeGame game;
        game.initialize();
        const auto state = game.snapshot();
        QVERIFY(state.food);
        QVERIFY(state.food->x >= 0 && state.food->x < state.width);
        QVERIFY(state.food->y >= 0 && state.food->y < state.height);
        QVERIFY(std::find(state.snake.begin(), state.snake.end(), *state.food) == state.snake.end());
    }

    void initializationAndSnapshot()
    {
        std::size_t freeCount = 0;
        SnakeGame game([&freeCount](std::size_t count) {
            freeCount = count;
            return 208;
        });

        compareSnapshots(game.snapshot(), GameSnapshot{});
        QVERIFY(!game.requestDirection(Direction::Up));
        const auto idle = game.step();
        QCOMPARE(idle.outcome, StepOutcome::NoChange);
        QCOMPARE(idle.endReason, EndReason::None);

        game.initialize();
        QCOMPARE(freeCount, std::size_t{397});
        GameSnapshot expected;
        expected.snake = {{10, 10}, {9, 10}, {8, 10}};
        expected.food = Cell{11, 10};
        compareSnapshots(game.snapshot(), expected);

        auto copy = game.snapshot();
        copy.snake.clear();
        copy.food.reset();
        copy.score = 100;
        compareSnapshots(game.snapshot(), expected);
    }

    void movementAndTurnLimit()
    {
        SnakeGame game(firstFreeCell);
        game.initialize();
        QCOMPARE(game.step().outcome, StepOutcome::Moved);
        QCOMPARE(game.snapshot().snake, (std::vector<Cell>{{11, 10}, {10, 10}, {9, 10}}));

        QVERIFY(!game.requestDirection(Direction::Right));
        QVERIFY(!game.requestDirection(Direction::Left));
        QVERIFY(!game.requestDirection(static_cast<Direction>(99)));
        QVERIFY(game.requestDirection(Direction::Up));
        QVERIFY(!game.requestDirection(Direction::Down));
        QVERIFY(!game.requestDirection(Direction::Right));
        QCOMPARE(game.snapshot().direction, Direction::Right);
        QCOMPARE(game.step().outcome, StepOutcome::Moved);
        QCOMPARE(game.snapshot().direction, Direction::Up);
        QCOMPARE(game.snapshot().snake, (std::vector<Cell>{{11, 9}, {11, 10}, {10, 10}}));

        QVERIFY(!game.requestDirection(Direction::Down));
        QVERIFY(game.requestDirection(Direction::Left));
        QCOMPARE(game.step().outcome, StepOutcome::Moved);
        QCOMPARE(game.snapshot().snake.front(), (Cell{10, 9}));
    }

    void growthAndFood()
    {
        std::vector<std::size_t> freeCounts;
        SnakeGame game([&freeCounts](std::size_t count) {
            freeCounts.push_back(count);
            return freeCounts.size() == 1 ? std::size_t{190} : count - 1;
        });
        game.initialize();
        QCOMPARE(game.snapshot().food, (std::optional<Cell>{{10, 9}}));

        QVERIFY(game.requestDirection(Direction::Up));
        const auto result = game.step();
        QCOMPARE(result.outcome, StepOutcome::Ate);
        QCOMPARE(result.endReason, EndReason::None);
        const auto state = game.snapshot();
        QCOMPARE(state.snake, (std::vector<Cell>{{10, 9}, {10, 10}, {9, 10}, {8, 10}}));
        QCOMPARE(state.food, (std::optional<Cell>{{19, 19}}));
        QCOMPARE(state.score, 10);
        QCOMPARE(freeCounts, (std::vector<std::size_t>{397, 396}));
    }

    void wallCollision()
    {
        SnakeGame game(firstFreeCell);
        GameSnapshot state;
        state.snake = {{1, 0}, {0, 0}, {0, 1}};
        state.food = Cell{19, 19};
        SnakeGameTestAccess::setState(game, state);

        QVERIFY(game.requestDirection(Direction::Up));
        const auto result = game.step();
        QCOMPARE(result.outcome, StepOutcome::Lost);
        QCOMPARE(result.endReason, EndReason::WallCollision);
        state.direction = Direction::Up;
        state.endReason = EndReason::WallCollision;
        compareSnapshots(game.snapshot(), state);
        verifyTerminal(game);
    }

    void bodyCollision()
    {
        SnakeGame game(firstFreeCell);
        GameSnapshot state;
        state.snake = {{2, 2}, {2, 3}, {1, 3}, {1, 2}, {0, 2}};
        state.direction = Direction::Up;
        state.food = Cell{19, 19};
        state.score = 20;
        SnakeGameTestAccess::setState(game, state);

        QVERIFY(game.requestDirection(Direction::Left));
        const auto result = game.step();
        QCOMPARE(result.outcome, StepOutcome::Lost);
        QCOMPARE(result.endReason, EndReason::SelfCollision);
        state.direction = Direction::Left;
        state.endReason = EndReason::SelfCollision;
        compareSnapshots(game.snapshot(), state);
        verifyTerminal(game);
    }

    void tailCell()
    {
        SnakeGame game(firstFreeCell);
        GameSnapshot state;
        state.snake = {{2, 2}, {2, 3}, {1, 3}, {1, 2}};
        state.direction = Direction::Up;
        state.food = Cell{19, 19};
        state.score = 10;
        SnakeGameTestAccess::setState(game, state);

        const auto tail = state.snake.back();
        QVERIFY(!SnakeGameTestAccess::hitsBody(game, tail, false));
        QVERIFY(SnakeGameTestAccess::hitsBody(game, tail, true));
        QVERIFY(game.requestDirection(Direction::Left));
        QCOMPARE(game.step().outcome, StepOutcome::Moved);
        state.direction = Direction::Left;
        state.snake = {{1, 2}, {2, 2}, {2, 3}, {1, 3}};
        compareSnapshots(game.snapshot(), state);
    }

    void fillsBoard()
    {
        bool randomCalled = false;
        SnakeGame game([&randomCalled](std::size_t) {
            randomCalled = true;
            return 0;
        });
        GameSnapshot state;
        // 蛇身沿相邻行折返连接，唯一空格位于蛇头左侧。
        for (int y = 0; y < state.height; ++y) {
            for (int column = 0; column < state.width; ++column) {
                const int x = y % 2 == 0 ? column : state.width - 1 - column;
                state.snake.push_back({x, y});
            }
        }
        state.food = state.snake.back();
        state.snake.pop_back();
        std::reverse(state.snake.begin(), state.snake.end());
        state.direction = Direction::Left;
        state.score = 3960;
        SnakeGameTestAccess::setState(game, state);

        const auto result = game.step();
        QCOMPARE(result.outcome, StepOutcome::Won);
        QCOMPARE(result.endReason, EndReason::BoardFilled);
        state.snake.insert(state.snake.begin(), *state.food);
        state.food.reset();
        state.score = 3970;
        state.endReason = EndReason::BoardFilled;
        compareSnapshots(game.snapshot(), state);
        verifyTerminal(game);
        QVERIFY(!randomCalled);
    }

    void reset()
    {
        SnakeGame game(firstFreeCell);
        game.initialize();
        const auto initial = game.snapshot();
        QVERIFY(game.requestDirection(Direction::Up));
        game.initialize();
        compareSnapshots(game.snapshot(), initial);
        QVERIFY(game.requestDirection(Direction::Down));

        game.clear();
        compareSnapshots(game.snapshot(), GameSnapshot{});
        QCOMPARE(game.step().outcome, StepOutcome::NoChange);
        game.initialize();
        QCOMPARE(game.step().outcome, StepOutcome::Moved);
        QCOMPARE(game.snapshot().direction, Direction::Right);

        for (int i = 0; i < 8; ++i)
            QCOMPARE(game.step().outcome, StepOutcome::Moved);
        QCOMPARE(game.step().outcome, StepOutcome::Lost);
        game.initialize();
        compareSnapshots(game.snapshot(), initial);
    }

    void randomFailurePreservesState()
    {
        QVERIFY_THROWS_EXCEPTION(std::invalid_argument, SnakeGame(SnakeGame::RandomIndex{}));
        enum class RandomBehavior { InitialFood, OutOfRange, Throws, FirstFreeCell };
        auto behavior = RandomBehavior::InitialFood;
        SnakeGame game([&behavior](std::size_t count) -> std::size_t {
            switch (behavior) {
            case RandomBehavior::InitialFood: return 190;
            case RandomBehavior::OutOfRange: return count;
            case RandomBehavior::Throws: throw std::runtime_error("random callback failed");
            case RandomBehavior::FirstFreeCell: return 0;
            }
            return count;
        });
        game.initialize();
        QVERIFY(game.requestDirection(Direction::Up));
        const auto previous = game.snapshot();

        behavior = RandomBehavior::OutOfRange;
        QVERIFY_THROWS_EXCEPTION(std::out_of_range, game.initialize());
        compareSnapshots(game.snapshot(), previous);
        QVERIFY_THROWS_EXCEPTION(std::out_of_range, game.step());
        compareSnapshots(game.snapshot(), previous);

        behavior = RandomBehavior::Throws;
        QVERIFY_THROWS_EXCEPTION(std::runtime_error, game.step());
        compareSnapshots(game.snapshot(), previous);
        QVERIFY(!game.requestDirection(Direction::Down));

        behavior = RandomBehavior::FirstFreeCell;
        QCOMPARE(game.step().outcome, StepOutcome::Ate);
        QCOMPARE(game.snapshot().direction, Direction::Up);
        QCOMPARE(game.snapshot().score, 10);
    }
};

QTEST_APPLESS_MAIN(TestSnakeGame)
#include "TestSnakeGame.moc"
