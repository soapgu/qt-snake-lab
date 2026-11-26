#pragma once

#include <CaliburnMicroQt/BootstrapperBase.h>

namespace snake {

class AppBootstrapper : public BootstrapperBase
{
public:
    using BootstrapperBase::BootstrapperBase;

protected:
    bool configure() override;
    void onStartup() override;
};

} // namespace snake
