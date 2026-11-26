#pragma once

#include "HomeViewModel.h"
#include <CaliburnMicroQt/Conductor.h>
#include <memory>

namespace snake {

class ShellViewModel final : public Conductor<ScreenViewModel>::Collection::OneActive
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("由应用装配层创建")

public:
    explicit ShellViewModel(std::unique_ptr<HomeViewModel> home, QObject *parent = nullptr);

    Q_INVOKABLE void closeWindow() { tryClose(); }
};

} // namespace snake
