#include "SettingsService.h"
#include "ISettingsStore.h"

#include <QDebug>

namespace snake {
namespace {

bool isValidScore(int score)
{
    return score >= 0 && score <= 3970 && score % 10 == 0;
}

} // namespace

SettingsService::SettingsService(ISettingsStore &store, QObject *parent)
    : QObject(parent), m_store(store)
{
}

void SettingsService::load()
{
    if (m_loaded)
        return;

    SettingsLoadResult loaded;
    try {
        loaded = m_store.load();
    } catch (...) {
        loaded.success = false;
    }
    if (!loaded.success)
        qWarning("部分或全部游戏设置读取失败，缺失字段使用默认值");

    const auto previous = m_records;
    SettingsRecord records;
    if (loaded.selectedDifficulty && difficultyIndex(*loaded.selectedDifficulty))
        records.selectedDifficulty = *loaded.selectedDifficulty;
    for (std::size_t index = 0; index < difficulties.size(); ++index) {
        if (loaded.highScores[index] && isValidScore(*loaded.highScores[index]))
            records.highScores[index] = *loaded.highScores[index];
    }

    m_records = records;
    m_loaded = true;
    if (previous.selectedDifficulty != records.selectedDifficulty)
        emit selectedDifficultyChanged();
    for (std::size_t index = 0; index < difficulties.size(); ++index) {
        if (previous.highScores[index] != records.highScores[index])
            emit highScoreChanged(difficulties[index]);
    }
}

SettingsRecord SettingsService::records() const
{
    return m_records;
}

Difficulty SettingsService::selectedDifficulty() const
{
    return m_records.selectedDifficulty;
}

int SettingsService::highScore(Difficulty difficulty) const
{
    const auto index = difficultyIndex(difficulty);
    return index ? m_records.highScores[*index] : 0;
}

bool SettingsService::setSelectedDifficulty(Difficulty difficulty)
{
    if (!m_loaded || !difficultyIndex(difficulty))
        return false;

    const bool changed = m_records.selectedDifficulty != difficulty;
    m_records.selectedDifficulty = difficulty;
    save();
    if (changed)
        emit selectedDifficultyChanged();
    return true;
}

bool SettingsService::recordScore(Difficulty difficulty, int score)
{
    const auto index = difficultyIndex(difficulty);
    if (!m_loaded || !index || !isValidScore(score))
        return false;

    const bool improved = score > m_records.highScores[*index];
    if (improved)
        m_records.highScores[*index] = score;
    if (improved || m_unsaved)
        save();
    if (improved)
        emit highScoreChanged(difficulty);
    return true;
}

void SettingsService::save()
{
    try {
        m_unsaved = !m_store.save(m_records);
    } catch (...) {
        m_unsaved = true;
    }
    if (m_unsaved)
        qWarning("游戏设置保存失败，后续修改时将重试");
}

} // namespace snake
