#pragma once

#include "ISettingsStore.h"

#include <QString>
#include <optional>

class QSettings;

namespace snake {

class QSettingsStore final : public ISettingsStore
{
public:
    QSettingsStore() = default;
    explicit QSettingsStore(const QString &iniFilePath);

    SettingsLoadResult load() override;
    bool save(const SettingsRecord &records) override;

private:
    QSettings openSettings() const;

    std::optional<QString> m_iniFilePath;
};

} // namespace snake
