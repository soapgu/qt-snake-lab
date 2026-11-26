#include "ShellViewModel.h"

#include <stdexcept>
#include <utility>

namespace snake {

ShellViewModel::ShellViewModel(std::unique_ptr<HomeViewModel> home, QObject *parent)
    : Conductor<ScreenViewModel>::Collection::OneActive(parent)
{
    auto *homeItem = home.get();
    if (!addItem(std::move(home)))
        throw std::invalid_argument("主界面需要可接管的首页");
    activateItem(homeItem);
}

} // namespace snake
