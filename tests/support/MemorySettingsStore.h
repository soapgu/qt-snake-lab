#pragma once

#include "ISettingsStore.h"

namespace snake {

class MemorySettingsStore final : public ISettingsStore
{
public:
    SettingsLoadResult readResult;
    SettingsRecord lastSave;
    int loadCalls = 0;
    int saveCalls = 0;
    bool saveSucceeds = true;

    SettingsLoadResult load() override
    {
        ++loadCalls;
        return readResult;
    }

    bool save(const SettingsRecord &records) override
    {
        ++saveCalls;
        lastSave = records;
        return saveSucceeds;
    }
};

} // namespace snake
