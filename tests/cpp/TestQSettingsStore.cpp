#include "QSettingsStore.h"
#include "SettingsService.h"

#include <QFile>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>

using namespace snake;

class TestQSettingsStore : public QObject
{
    Q_OBJECT

private slots:
    void fourKeysRoundTripAcrossInstances()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const auto path = directory.filePath(QStringLiteral("settings.ini"));
        {
            QSettings unrelated(path, QSettings::IniFormat);
            unrelated.setValue(QStringLiteral("custom/keep"), QStringLiteral("preserved"));
            unrelated.sync();
            QCOMPARE(unrelated.status(), QSettings::NoError);
        }

        {
            QSettingsStore store(path);
            SettingsService settings(store);
            settings.load();
            QVERIFY(settings.setSelectedDifficulty(Difficulty::Hard));
            QVERIFY(settings.recordScore(Difficulty::Easy, 80));
            QVERIFY(settings.recordScore(Difficulty::Normal, 160));
            QVERIFY(settings.recordScore(Difficulty::Hard, 3970));
        }

        QSettingsStore reopened(path);
        const auto result = reopened.load();
        QVERIFY(result.success);
        QCOMPARE(result.selectedDifficulty, std::optional<Difficulty>{Difficulty::Hard});
        QCOMPARE(result.highScores, (std::array<std::optional<int>, 3>{80, 160, 3970}));
        QSettings raw(path, QSettings::IniFormat);
        QCOMPARE(raw.value(QStringLiteral("v1/difficulty")).toString(), QStringLiteral("hard"));
        QCOMPARE(raw.value(QStringLiteral("custom/keep")).toString(), QStringLiteral("preserved"));
        QCOMPARE(raw.allKeys().size(), 5);
    }

    void missingAndMalformedFieldsRemainIndependent()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const auto path = directory.filePath(QStringLiteral("settings.ini"));
        QSettings raw(path, QSettings::IniFormat);
        raw.setValue(QStringLiteral("v1/difficulty"), QStringLiteral("Hard"));
        raw.setValue(QStringLiteral("v1/highScores/easy"), QStringLiteral("80"));
        raw.setValue(QStringLiteral("v1/highScores/normal"), QStringLiteral("100.0"));
        raw.sync();

        QSettingsStore store(path);
        const auto result = store.load();
        QVERIFY(result.success);
        QVERIFY(!result.selectedDifficulty);
        QCOMPARE(result.highScores, (std::array<std::optional<int>, 3>{80, std::nullopt, std::nullopt}));
    }

    void scoreDecoding_data()
    {
        QTest::addColumn<QVariant>("stored");
        QTest::addColumn<bool>("valid");
        QTest::addColumn<int>("expected");

        QTest::newRow("integer") << QVariant(80) << true << 80;
        QTest::newRow("unsigned") << QVariant::fromValue<qulonglong>(40) << true << 40;
        QTest::newRow("complete-text") << QVariant(QStringLiteral("+70")) << true << 70;
        QTest::newRow("negative") << QVariant(QStringLiteral("-10")) << true << -10;
        QTest::newRow("non-multiple-left-to-service") << QVariant(83) << true << 83;
        QTest::newRow("bool") << QVariant(true) << false << 0;
        QTest::newRow("double") << QVariant(13.5) << false << 0;
        QTest::newRow("decimal-text") << QVariant(QStringLiteral("80.0")) << false << 0;
        QTest::newRow("partial-text") << QVariant(QStringLiteral("80x")) << false << 0;
        QTest::newRow("sign-only") << QVariant(QStringLiteral("+")) << false << 0;
        QTest::newRow("overflow-text") << QVariant(QStringLiteral("2147483648")) << false << 0;
        QTest::newRow("overflow-unsigned") << QVariant::fromValue<qulonglong>(42949672960ULL) << false << 0;
    }

    void scoreDecoding()
    {
        QFETCH(QVariant, stored);
        QFETCH(bool, valid);
        QFETCH(int, expected);

        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const auto path = directory.filePath(QStringLiteral("settings.ini"));
        QSettings raw(path, QSettings::IniFormat);
        raw.setValue(QStringLiteral("v1/highScores/easy"), stored);
        raw.sync();
        QCOMPARE(raw.status(), QSettings::NoError);
        QSettingsStore store(path);
        const auto result = store.load();
        QVERIFY(result.success);
        QCOMPARE(result.highScores[0], valid ? std::optional<int>{expected} : std::nullopt);
    }

    void malformedFileReportsPartialReadFailure()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const auto path = directory.filePath(QStringLiteral("malformed.ini"));
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        const QByteArray contents = "[v1]\ndifficulty=easy\n[broken\n";
        QCOMPARE(file.write(contents), contents.size());
        file.close();

        QSettingsStore store(path);
        const auto result = store.load();
        QVERIFY(!result.success);
        QCOMPARE(result.selectedDifficulty, std::optional<Difficulty>{Difficulty::Easy});
    }

    void impossiblePathReportsWriteFailure()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        QFile regularFile(directory.filePath(QStringLiteral("file")));
        QVERIFY(regularFile.open(QIODevice::WriteOnly));
        regularFile.close();

        QSettingsStore store(regularFile.fileName() + QStringLiteral("/settings.ini"));
        QVERIFY(!store.save(SettingsRecord{}));
    }
};

QTEST_APPLESS_MAIN(TestQSettingsStore)
#include "TestQSettingsStore.moc"
