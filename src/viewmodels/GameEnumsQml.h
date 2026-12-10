#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

namespace snake {

class GameEnumsQml : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(GameEnums)
    QML_UNCREATABLE("提供游戏枚举")
    Q_CLASSINFO("RegisterEnumClassesUnscoped", "false")

public:
    enum class Direction { Up, Down, Left, Right };
    Q_ENUM(Direction)

    enum class CellType { Empty, Head, Body, Food };
    Q_ENUM(CellType)
};

} // namespace snake
