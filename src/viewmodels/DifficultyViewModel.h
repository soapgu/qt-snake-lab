#pragma once

#include <CaliburnMicroQt/ViewModelBase.h>
#include "SettingsTypes.h"
#include <QString>
#include <memory>

class IWindowManager;

namespace snake {

class GameSessionService;
class SettingsService;

class DifficultyViewModel final : public ViewModelBase
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("由应用装配层创建")
    Q_PROPERTY(int selectedDifficulty READ selectedDifficulty NOTIFY selectedDifficultyChanged)
    Q_PROPERTY(QString selectedDifficultyName READ selectedDifficultyName NOTIFY selectedDifficultyChanged)
    Q_PROPERTY(int selectedIntervalMs READ selectedIntervalMs NOTIFY selectedDifficultyChanged)
    Q_PROPERTY(int easyBestScore READ easyBestScore NOTIFY easyBestScoreChanged)
    Q_PROPERTY(int normalBestScore READ normalBestScore NOTIFY normalBestScoreChanged)
    Q_PROPERTY(int hardBestScore READ hardBestScore NOTIFY hardBestScoreChanged)
    Q_PROPERTY(int selectedBestScore READ selectedBestScore NOTIFY selectedBestScoreChanged)
    Q_PROPERTY(bool canSelectDifficulty READ canSelectDifficulty NOTIFY canSelectDifficultyChanged)

public:
    DifficultyViewModel(GameSessionService &session, SettingsService &settings,
                        std::shared_ptr<IWindowManager> windows);

    int selectedDifficulty() const;
    QString selectedDifficultyName() const;
    int selectedIntervalMs() const;
    int easyBestScore() const;
    int normalBestScore() const;
    int hardBestScore() const;
    int selectedBestScore() const { return m_selectedBestScore; }
    bool canSelectDifficulty() const { return m_canSelectDifficulty; }

    void setInteractionEnabled(bool enabled);
    Q_INVOKABLE void selectDifficulty(int index);

signals:
    void selectedDifficultyChanged();
    void easyBestScoreChanged();
    void normalBestScoreChanged();
    void hardBestScoreChanged();
    void selectedBestScoreChanged();
    void canSelectDifficultyChanged();

private:
    void updateAvailability();

    GameSessionService &m_session;
    SettingsService &m_settings;
    std::shared_ptr<IWindowManager> m_windows;
    int m_selectedBestScore;
    bool m_interactionEnabled = false;
    bool m_canSelectDifficulty = false;
};

} // namespace snake
