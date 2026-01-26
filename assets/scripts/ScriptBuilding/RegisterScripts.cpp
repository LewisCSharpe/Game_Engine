#include "UserScriptInterface.h"
#include <iostream>

namespace ENGINE
{
    class ScriptRegistry;
}

/**
 * @brief Exported function called by the engine when loading UserScripts.dll
 */
extern "C" void RegisterScripts(ENGINE::ScriptRegistry* registry)
{
    if (!registry)
    {
        std::cerr << "RegisterScripts: Invalid ScriptRegistry pointer!" << std::endl;
        return;
    }

    auto& registrationFunctions = UserScriptRegistration::GetRegistrationFunctions();
    
    for (auto func : registrationFunctions)
    {
        if (func)
        {
            func(registry);
        }
    }
}

/**
 * @brief Exported function called by the engine to provide function pointers for script-to-engine calls
 */
extern "C" void RegisterEngineAPI(const ENGINE::API::EngineAPIFunctions* functions)
{
    if (!functions)
    {
        std::cerr << "RegisterEngineAPI: Received NULL function pointer!" << std::endl;
        return;
    }

    // Set the function pointers in this DLL's instance
    ENGINE::API::GetEngineAPIFunctions() = *functions;
}
