#pragma once

#include "ITickSource.h"

#include <QTimer>

namespace snake {

class QtTickSource final : public ITickSource
{
public:
    explicit QtTickSource(QObject *parent = nullptr);

    void arm(int delayMs) override;
    void disarm() override;
    bool armed() const override;

private:
    QTimer m_timer;
};

} // namespace snake
