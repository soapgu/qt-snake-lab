#pragma once

#include "ShellViewModel.h"

#include <CaliburnMicroQt/InstanceProvider.h>
#include <CaliburnMicroQt/IoC.h>
#include <CaliburnMicroQt/WindowManager.h>
#include <boost/di.hpp>
#include <memory>
#include <utility>

namespace boost::di {

template<>
struct ctor_traits<snake::HomeViewModel>
{
    BOOST_DI_INJECT_TRAITS(std::shared_ptr<IWindowManager>);
};

template<>
struct ctor_traits<snake::ShellViewModel>
{
    BOOST_DI_INJECT_TRAITS(std::unique_ptr<snake::HomeViewModel>);
};

} // namespace boost::di

namespace snake {

inline auto makeApplicationInjector()
{
    std::shared_ptr<IWindowManager> windows = std::make_shared<WindowManager>();
    return boost::di::make_injector(boost::di::bind<IWindowManager>.to(std::move(windows)));
}

using ApplicationInstanceProvider = InstanceProvider<decltype(makeApplicationInjector())>;
using IoC = TypedIoC<ApplicationInstanceProvider>;

inline std::shared_ptr<ApplicationInstanceProvider> makeApplicationProvider()
{
    return std::make_shared<ApplicationInstanceProvider>(makeApplicationInjector());
}

} // namespace snake
