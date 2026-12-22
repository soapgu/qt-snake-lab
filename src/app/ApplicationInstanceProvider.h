#pragma once

#include "ShellViewModel.h"
#include "GameSessionService.h"
#include "PauseViewModel.h"
#include "ResultViewModel.h"
#include "SettingsService.h"

#include <CaliburnMicroQt/BootstrapperBase.h>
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

// 使用跨编译单元一致的公开类型，只列出直接通过 IoC 请求的对象。
using ApplicationInjector = boost::di::injector<
    std::shared_ptr<IWindowManager>,
    std::unique_ptr<ShellViewModel>,
    std::unique_ptr<GameViewModel>,
    std::unique_ptr<PauseViewModel>,
    std::unique_ptr<ResultViewModel>,
    std::unique_ptr<GameStatusViewModel>>;

ApplicationInjector makeApplicationInjector(GameSessionService &session, SettingsService &settings);

inline auto makeApplicationProvider(GameSessionService &session, SettingsService &settings)
{
    return makeInstanceProvider(makeApplicationInjector(session, settings));
}

} // namespace snake

struct IoCAdapter : ApplicationIoC<snake::makeApplicationProvider>
{
    [[nodiscard]] static bool Configure(BootstrapperBase &bootstrapper,
                                        snake::GameSessionService &session,
                                        snake::SettingsService &settings)
    {
        return IoC::Configure(bootstrapper, session, settings);
    }
};
