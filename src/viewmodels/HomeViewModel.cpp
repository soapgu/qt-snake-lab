#include "HomeViewModel.h"

#include <CaliburnMicroQt/IWindowManager.h>
#include <stdexcept>
#include <utility>

namespace snake {

HomeViewModel::HomeViewModel(std::shared_ptr<IWindowManager> windows, QObject *parent)
    : ScreenViewModel(parent), m_windows(std::move(windows))
{
    if (!m_windows)
        throw std::invalid_argument("首页需要窗口服务");
}

} // namespace snake
