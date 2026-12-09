#pragma once

#include "SettingsTypes.h"

#include <QMetaType>
#include <QObject>

namespace snake {

class ISettingsStore;

class SettingsService : public QObject
{
    Q_OBJECT

public:
    explicit SettingsService(ISettingsStore &store, QObject *parent = nullptr);

    void load();
    SettingsRecord records() const;
    Difficulty selectedDifficulty() const;
    int highScore(Difficulty difficulty) const;
    bool setSelectedDifficulty(Difficulty difficulty);
    bool recordScore(Difficulty difficulty, int score);

signals:
    void selectedDifficultyChanged();
    void highScoreChanged(snake::Difficulty difficulty);

private:
    void save();

    ISettingsStore &m_store;
    SettingsRecord m_records;
    bool m_loaded = false;
    bool m_unsaved = false;
};

} // namespace snake

Q_DECLARE_METATYPE(snake::Difficulty)
