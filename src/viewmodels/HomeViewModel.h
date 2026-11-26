#pragma once

#include <CaliburnMicroQt/ScreenViewModel.h>
#include <memory>

class IWindowManager;

namespace snake {

class HomeViewModel final : public ScreenViewModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("由应用装配层创建")

public:
    explicit HomeViewModel(std::shared_ptr<IWindowManager> windows, QObject *parent = nullptr);

    IWindowManager *windowManager() const { return m_windows.get(); }

private:
    std::shared_ptr<IWindowManager> m_windows;
};

} // namespace snake
