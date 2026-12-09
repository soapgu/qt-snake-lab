#include "HomeViewModel.h"

#include <CaliburnMicroQt/IWindowManager.h>
#include <stdexcept>
#include <utility>

namespace snake {

HomeViewModel::HomeViewModel(std::shared_ptr<IWindowManager> windows,
                             std::unique_ptr<DifficultyViewModel> difficulty)
    : m_windows(std::move(windows)), m_difficulty(difficulty.get())
{
    if (!m_windows || !m_difficulty || m_difficulty->parent() || m_difficulty->thread() != thread())
        throw std::invalid_argument("首页需要窗口服务和可接管的难度模型");

    m_difficulty->setParent(this);
    difficulty.release();
}

void HomeViewModel::onActivate()
{
    m_difficulty->setInteractionEnabled(true);
}

void HomeViewModel::onDeactivate(bool)
{
    m_difficulty->setInteractionEnabled(false);
}

} // namespace snake
