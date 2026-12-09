#pragma once

#include <QObject>

namespace snake {

class ITickSource : public QObject
{
    Q_OBJECT

public:
    using QObject::QObject;

    virtual void arm(int delayMs) = 0;
    virtual void disarm() = 0;
    virtual bool armed() const = 0;

signals:
    void timeout();
};

} // namespace snake
