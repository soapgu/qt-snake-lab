#include "QSettingsStore.h"

#include <QDebug>
#include <QSettings>
#include <QVariant>
#include <limits>

namespace snake {
namespace {

const QString difficultyKey = QStringLiteral("v1/difficulty");
const std::array<QString, difficulties.size()> difficultyNames{
    QStringLiteral("easy"), QStringLiteral("normal"), QStringLiteral("hard")
};

QString scoreKey(std::size_t index)
{
    return QStringLiteral("v1/highScores/") + difficultyNames[index];
}

std::optional<Difficulty> decodeDifficulty(const QVariant &value)
{
    if (value.typeId() != QMetaType::QString)
        return std::nullopt;
    const auto name = value.toString();
    for (std::size_t index = 0; index < difficulties.size(); ++index) {
        if (name == difficultyNames[index])
            return difficulties[index];
    }
    return std::nullopt;
}

std::optional<int> decodeIntegerText(const QString &text)
{
    if (text.isEmpty())
        return std::nullopt;
    const qsizetype firstDigit = text.front() == u'+' || text.front() == u'-' ? 1 : 0;
    if (firstDigit == text.size())
        return std::nullopt;
    for (qsizetype index = firstDigit; index < text.size(); ++index) {
        if (text[index] < u'0' || text[index] > u'9')
            return std::nullopt;
    }
    bool ok = false;
    const int result = text.toInt(&ok, 10);
    return ok ? std::optional<int>{result} : std::nullopt;
}

std::optional<int> decodeScore(const QVariant &value)
{
    switch (value.typeId()) {
    case QMetaType::QString:
        return decodeIntegerText(value.toString());
    case QMetaType::Char:
    case QMetaType::SChar:
    case QMetaType::Short:
    case QMetaType::Int:
    case QMetaType::Long:
    case QMetaType::LongLong: {
        bool ok = false;
        const auto number = value.toLongLong(&ok);
        if (ok && number >= std::numeric_limits<int>::min()
               && number <= std::numeric_limits<int>::max()) {
            return static_cast<int>(number);
        }
        return std::nullopt;
    }
    case QMetaType::UChar:
    case QMetaType::UShort:
    case QMetaType::UInt:
    case QMetaType::ULong:
    case QMetaType::ULongLong: {
        bool ok = false;
        const auto number = value.toULongLong(&ok);
        if (ok && number <= static_cast<qulonglong>(std::numeric_limits<int>::max()))
            return static_cast<int>(number);
        return std::nullopt;
    }
    default:
        return std::nullopt;
    }
}

} // namespace

QSettingsStore::QSettingsStore(const QString &iniFilePath)
    : m_iniFilePath(iniFilePath)
{
}

QSettings QSettingsStore::openSettings() const
{
    if (m_iniFilePath)
        return QSettings(*m_iniFilePath, QSettings::IniFormat);
    return QSettings(QSettings::NativeFormat, QSettings::UserScope,
                     QStringLiteral("soapgu"), QStringLiteral("QtSnakeLab"));
}

SettingsLoadResult QSettingsStore::load()
{
    SettingsLoadResult result;
    auto settings = openSettings();
    settings.setFallbacksEnabled(false);
    result.selectedDifficulty = decodeDifficulty(settings.value(difficultyKey));
    for (std::size_t index = 0; index < difficulties.size(); ++index)
        result.highScores[index] = decodeScore(settings.value(scoreKey(index)));

    result.success = settings.status() == QSettings::NoError;
    if (!result.success)
        qWarning() << "QSettings 读取失败，状态" << settings.status();
    return result;
}

bool QSettingsStore::save(const SettingsRecord &records)
{
    const auto selected = difficultyIndex(records.selectedDifficulty);
    if (!selected)
        return false;

    auto settings = openSettings();
    settings.setFallbacksEnabled(false);
    settings.setAtomicSyncRequired(true);
    settings.setValue(difficultyKey, difficultyNames[*selected]);
    for (std::size_t index = 0; index < difficulties.size(); ++index)
        settings.setValue(scoreKey(index), records.highScores[index]);

    settings.sync();
    const auto status = settings.status();
    if (status != QSettings::NoError)
        qWarning() << "QSettings 保存失败，状态" << status;
    return status == QSettings::NoError;
}

} // namespace snake
