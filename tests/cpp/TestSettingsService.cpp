#include "SettingsService.h"
#include "../support/MemorySettingsStore.h"

#include <QtTest>

using namespace snake;

class TestSettingsService : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        qRegisterMetaType<Difficulty>();
    }

    void loadsOnceWithDefaultsAndCompleteNotifications()
    {
        MemorySettingsStore store;
        SettingsService settings(store);
        QCOMPARE(settings.selectedDifficulty(), Difficulty::Normal);
        QCOMPARE(settings.records().highScores, (std::array<int, 3>{0, 0, 0}));
        QVERIFY(!settings.setSelectedDifficulty(Difficulty::Hard));
        QVERIFY(!settings.recordScore(Difficulty::Hard, 30));

        store.readResult = {Difficulty::Hard, {20, 17, 3970}, false};
        QSignalSpy difficultyChanges(&settings, &SettingsService::selectedDifficultyChanged);
        QSignalSpy scoreChanges(&settings, &SettingsService::highScoreChanged);
        connect(&settings, &SettingsService::selectedDifficultyChanged, this, [&] {
            QCOMPARE(settings.records().highScores, (std::array<int, 3>{20, 0, 3970}));
            settings.load();
        });
        connect(&settings, &SettingsService::highScoreChanged, this, [&](Difficulty) {
            QCOMPARE(settings.selectedDifficulty(), Difficulty::Hard);
            QCOMPARE(settings.highScore(Difficulty::Hard), 3970);
        });

        settings.load();
        QCOMPARE(difficultyChanges.count(), 1);
        QCOMPARE(scoreChanges.count(), 2);
        QCOMPARE(scoreChanges[0][0].value<Difficulty>(), Difficulty::Easy);
        QCOMPARE(scoreChanges[1][0].value<Difficulty>(), Difficulty::Hard);
        QCOMPARE(store.saveCalls, 0);

        store.readResult = {};
        settings.load();
        QCOMPARE(settings.highScore(Difficulty::Easy), 20);
        QCOMPARE(store.loadCalls, 1);
    }

    void invalidFieldsFallBackIndependently()
    {
        MemorySettingsStore store;
        store.readResult = {static_cast<Difficulty>(9), {-10, 3980, 70}, true};
        SettingsService settings(store);
        settings.load();
        QCOMPARE(settings.selectedDifficulty(), Difficulty::Normal);
        QCOMPARE(settings.records().highScores, (std::array<int, 3>{0, 0, 70}));
        QCOMPARE(store.saveCalls, 0);
    }

    void validatesChangesAndKeepsPerDifficultyMaximum()
    {
        MemorySettingsStore store;
        SettingsService settings(store);
        settings.load();
        QSignalSpy difficultyChanges(&settings, &SettingsService::selectedDifficultyChanged);
        QSignalSpy scoreChanges(&settings, &SettingsService::highScoreChanged);

        QVERIFY(!settings.setSelectedDifficulty(static_cast<Difficulty>(9)));
        QVERIFY(!settings.recordScore(static_cast<Difficulty>(9), 10));
        QVERIFY(!settings.recordScore(Difficulty::Easy, -10));
        QVERIFY(!settings.recordScore(Difficulty::Easy, 3980));
        QVERIFY(!settings.recordScore(Difficulty::Easy, 15));
        QCOMPARE(store.saveCalls, 0);

        QVERIFY(settings.setSelectedDifficulty(Difficulty::Easy));
        QVERIFY(settings.setSelectedDifficulty(Difficulty::Easy));
        QCOMPARE(difficultyChanges.count(), 1);
        QCOMPARE(store.saveCalls, 2);

        QVERIFY(settings.recordScore(Difficulty::Easy, 40));
        QVERIFY(settings.recordScore(Difficulty::Easy, 40));
        QVERIFY(settings.recordScore(Difficulty::Easy, 10));
        QVERIFY(settings.recordScore(Difficulty::Hard, 90));
        QCOMPARE(settings.records().highScores, (std::array<int, 3>{40, 0, 90}));
        QCOMPARE(store.saveCalls, 4);
        QCOMPARE(scoreChanges.count(), 2);
        QCOMPARE(scoreChanges[0][0].value<Difficulty>(), Difficulty::Easy);
        QCOMPARE(scoreChanges[1][0].value<Difficulty>(), Difficulty::Hard);
    }

    void retriesFullCacheWithoutRepeatingNotifications()
    {
        MemorySettingsStore store;
        SettingsService settings(store);
        settings.load();
        QSignalSpy difficultyChanges(&settings, &SettingsService::selectedDifficultyChanged);
        QSignalSpy scoreChanges(&settings, &SettingsService::highScoreChanged);

        store.saveSucceeds = false;
        QVERIFY(settings.setSelectedDifficulty(Difficulty::Hard));
        QVERIFY(settings.recordScore(Difficulty::Easy, 70));
        QCOMPARE(store.saveCalls, 2);
        QCOMPARE(settings.selectedDifficulty(), Difficulty::Hard);
        QCOMPARE(settings.highScore(Difficulty::Easy), 70);
        QCOMPARE(difficultyChanges.count(), 1);
        QCOMPARE(scoreChanges.count(), 1);

        store.saveSucceeds = true;
        QVERIFY(settings.recordScore(Difficulty::Easy, 30));
        QCOMPARE(store.saveCalls, 3);
        QCOMPARE(store.lastSave.selectedDifficulty, Difficulty::Hard);
        QCOMPARE(store.lastSave.highScores, (std::array<int, 3>{70, 0, 0}));
        QVERIFY(settings.recordScore(Difficulty::Easy, 30));
        QCOMPARE(store.saveCalls, 3);
        QCOMPARE(difficultyChanges.count(), 1);
        QCOMPARE(scoreChanges.count(), 1);
    }
};

QTEST_APPLESS_MAIN(TestSettingsService)
#include "TestSettingsService.moc"
