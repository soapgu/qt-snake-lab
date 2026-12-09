#include "QtTickSource.h"

namespace snake {

QtTickSource::QtTickSource(QObject *parent)
    : ITickSource(parent), m_timer(this)
{
    m_timer.setSingleShot(true);
    m_timer.setTimerType(Qt::PreciseTimer);
    connect(&m_timer, &QTimer::timeout, this, &ITickSource::timeout, Qt::DirectConnection);
}

void QtTickSource::arm(int delayMs)
{
    if (delayMs > 0)
        m_timer.start(delayMs);
}

void QtTickSource::disarm()
{
    m_timer.stop();
}

bool QtTickSource::armed() const
{
    return m_timer.isActive();
}

} // namespace snake
