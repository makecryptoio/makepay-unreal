#include "Modules/ModuleManager.h"

class FMakePayModule : public IModuleInterface
{
public:
    virtual void StartupModule() override
    {
    }

    virtual void ShutdownModule() override
    {
    }
};

IMPLEMENT_MODULE(FMakePayModule, MakePay)
