#include "SnakeGame.h"

#include <algorithm>
#include <array>
#include <iterator>
#include <random>
#include <stdexcept>
#include <utility>

namespace snake {
namespace {

constexpr int pointsPerFood = 10;

std::optional<Cell> directionOffset(Direction direction)
{
    switch (direction) {
    case Direction::Up: return Cell{0, -1};
    case Direction::Down: return Cell{0, 1};
    case Direction::Left: return Cell{-1, 0};
    case Direction::Right: return Cell{1, 0};
    }
    return std::nullopt;
}

} // namespace

SnakeGame::SnakeGame()
    : SnakeGame([engine = std::mt19937{std::random_device{}()}](std::size_t count) mutable {
        return std::uniform_int_distribution<std::size_t>{0, count - 1}(engine);
    })
{
}

SnakeGame::SnakeGame(RandomIndex randomIndex)
    : m_randomIndex(std::move(randomIndex))
{
    if (!m_randomIndex)
        throw std::invalid_argument("SnakeGame requires a random index callback");
}

void SnakeGame::initialize()
{
    GameSnapshot initial;
    initial.snake = {{10, 10}, {9, 10}, {8, 10}};
    initial.food = chooseFood(initial);

    m_state = std::move(initial);
    m_pendingDirection.reset();
}

void SnakeGame::clear()
{
    m_state = {};
    m_pendingDirection.reset();
}

bool SnakeGame::requestDirection(Direction direction)
{
    if (!isPlaying() || m_pendingDirection || direction == m_state.direction)
        return false;

    const auto requested = directionOffset(direction);
    const auto current = *directionOffset(m_state.direction);
    if (!requested || *requested == Cell{-current.x, -current.y})
        return false;

    m_pendingDirection = direction;
    return true;
}

StepResult SnakeGame::step()
{
    if (!isPlaying())
        return {StepOutcome::NoChange, m_state.endReason};

    const auto direction = m_pendingDirection.value_or(m_state.direction);
    const auto offset = *directionOffset(direction);
    const auto head = m_state.snake.front();
    const Cell target{head.x + offset.x, head.y + offset.y};
    const bool grows = m_state.food == target;
    const bool hitsWall = target.x < 0 || target.x >= m_state.width
        || target.y < 0 || target.y >= m_state.height;

    if (hitsWall || hitsBody(target, grows)) {
        m_state.direction = direction;
        m_state.endReason = hitsWall ? EndReason::WallCollision : EndReason::SelfCollision;
        m_pendingDirection.reset();
        return {StepOutcome::Lost, m_state.endReason};
    }

    auto outcome = StepOutcome::Moved;
    if (grows) {
        // 先完成食物选择，随机回调失败时保留原棋盘和待转向。
        auto next = m_state;
        next.snake.insert(next.snake.begin(), target);
        next.score += pointsPerFood;
        next.food = chooseFood(next);
        if (next.food) {
            outcome = StepOutcome::Ate;
        } else {
            next.endReason = EndReason::BoardFilled;
            outcome = StepOutcome::Won;
        }
        m_state = std::move(next);
    } else {
        m_state.snake.insert(m_state.snake.begin(), target);
        m_state.snake.pop_back();
    }

    m_state.direction = direction;
    m_pendingDirection.reset();
    return {outcome, m_state.endReason};
}

GameSnapshot SnakeGame::snapshot() const
{
    return m_state;
}

bool SnakeGame::isPlaying() const
{
    return !m_state.snake.empty() && m_state.endReason == EndReason::None;
}

bool SnakeGame::hitsBody(Cell target, bool grows) const
{
    const auto end = grows ? m_state.snake.end() : std::prev(m_state.snake.end());
    return std::find(m_state.snake.begin(), end, target) != end;
}

std::optional<Cell> SnakeGame::chooseFood(const GameSnapshot &state)
{
    constexpr auto capacity = GameSnapshot::boardWidth * GameSnapshot::boardHeight;
    // 满格时无需枚举空格，也无需调用随机源。
    if (state.snake.size() == capacity)
        return std::nullopt;

    std::array<bool, capacity> occupied{};
    for (const auto &cell : state.snake)
        occupied[cell.y * state.width + cell.x] = true;

    std::array<Cell, capacity> freeCells;
    std::size_t count = 0;
    for (int y = 0; y < state.height; ++y) {
        for (int x = 0; x < state.width; ++x) {
            if (!occupied[y * state.width + x])
                freeCells[count++] = {x, y};
        }
    }

    const auto index = m_randomIndex(count);
    if (index >= count)
        throw std::out_of_range("SnakeGame random index is outside the free cells");
    return freeCells[index];
}

} // namespace snake
