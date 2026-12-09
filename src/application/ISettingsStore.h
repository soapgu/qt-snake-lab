#pragma once

#include "SettingsTypes.h"

namespace snake {

class ISettingsStore
{
public:
    virtual ~ISettingsStore() = default;

    virtual SettingsLoadResult load() = 0;
    virtual bool save(const SettingsRecord &records) = 0;
};

} // namespace snake
