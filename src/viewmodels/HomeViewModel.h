#pragma once

#include "DifficultyViewModel.h"

#include <CaliburnMicroQt/ScreenViewModel.h>
#include <memory>

class IWindowManager;

namespace snake {

class HomeViewModel final : public ScreenViewModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("由应用装配层创建")
    Q_PROPERTY(snake::DifficultyViewModel *difficulty READ difficulty CONSTANT)

public:
    HomeViewModel(std::shared_ptr<IWindowManager> windows,
                  std::unique_ptr<DifficultyViewModel> difficulty);

    DifficultyViewModel *difficulty() const { return m_difficulty; }
    IWindowManager *windowManager() const { return m_windows.get(); }

protected:
    void onActivate() override;
    void onDeactivate(bool close) override;

private:
    std::shared_ptr<IWindowManager> m_windows;
    DifficultyViewModel *m_difficulty;
};

} // namespace snake
