#pragma once

#include "ITickSource.h"

#include <cstddef>
#include <optional>

namespace snake {

class ManualTickSource final : public ITickSource
{
public:
    void arm(int delayMs) override
    {
        if (delayMs <= 0)
            return;
        m_current = ++m_generation;
        m_delayMs = delayMs;
    }

    void disarm() override { m_current.reset(); }
    bool armed() const override { return m_current.has_value(); }
    int delayMs() const { return m_delayMs; }
    std::size_t generation() const { return m_generation; }

    bool fire(std::size_t generation)
    {
        if (m_current != generation)
            return false;
        m_current.reset();
        emit timeout();
        return true;
    }

    bool fire() { return fire(m_generation); }

private:
    std::optional<std::size_t> m_current;
    std::size_t m_generation = 0;
    int m_delayMs = 0;
};

} // namespace snake
