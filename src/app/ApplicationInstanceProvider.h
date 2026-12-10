#pragma once

#include "ShellViewModel.h"
#include "GameSessionService.h"
#include "PauseViewModel.h"
#include "ResultViewModel.h"
#include "SettingsService.h"

#include <CaliburnMicroQt/InstanceProvider.h>
#include <CaliburnMicroQt/IoC.h>
#include <CaliburnMicroQt/WindowManager.h>
#include <boost/di.hpp>
#include <memory>
#include <utility>

namespace boost::di {

template<>
struct ctor_traits<snake::DifficultyViewModel>
{
    BOOST_DI_INJECT_TRAITS(snake::GameSessionService &, snake::SettingsService &,
                           std::shared_ptr<IWindowManager>);
};

template<>
struct ctor_traits<snake::HomeViewModel>
{
    BOOST_DI_INJECT_TRAITS(snake::GameSessionService &, std::shared_ptr<IWindowManager>,
                           std::unique_ptr<snake::DifficultyViewModel>);
};

template<>
struct ctor_traits<snake::ShellViewModel>
{
    BOOST_DI_INJECT_TRAITS(std::unique_ptr<snake::HomeViewModel>);
};

template<>
struct ctor_traits<snake::BoardViewModel>
{
    BOOST_DI_INJECT_TRAITS(snake::GameSessionService &, std::shared_ptr<IWindowManager>);
};

template<>
struct ctor_traits<snake::GameStatusViewModel>
{
    BOOST_DI_INJECT_TRAITS(snake::GameSessionService &, snake::SettingsService &);
};

template<>
struct ctor_traits<snake::PauseViewModel>
{
    BOOST_DI_INJECT_TRAITS(snake::GameSessionService &);
};

template<>
struct ctor_traits<snake::ResultViewModel>
{
    BOOST_DI_INJECT_TRAITS(snake::GameSessionService &, snake::SettingsService &);
};

template<>
struct ctor_traits<snake::GameViewModel>
{
    BOOST_DI_INJECT_TRAITS(snake::GameSessionService &, std::shared_ptr<IWindowManager>,
                           std::unique_ptr<snake::BoardViewModel>, std::unique_ptr<snake::GameStatusViewModel>);
};

} // namespace boost::di

namespace snake {

inline auto makeApplicationInjector(GameSessionService &session, SettingsService &settings)
{
    std::shared_ptr<IWindowManager> windows = std::make_shared<WindowManager>();
    return boost::di::make_injector(
        boost::di::bind<GameSessionService>.to(session),
        boost::di::bind<SettingsService>.to(settings),
        boost::di::bind<IWindowManager>.to(std::move(windows)));
}

using ApplicationInstanceProvider = InstanceProvider<decltype(makeApplicationInjector(
    std::declval<GameSessionService &>(), std::declval<SettingsService &>()))>;
using IoC = TypedIoC<ApplicationInstanceProvider>;

inline std::shared_ptr<ApplicationInstanceProvider> makeApplicationProvider(
    GameSessionService &session, SettingsService &settings)
{
    return std::make_shared<ApplicationInstanceProvider>(makeApplicationInjector(session, settings));
}

} // namespace snake
