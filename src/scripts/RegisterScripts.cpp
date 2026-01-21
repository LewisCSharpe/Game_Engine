// Central registration file for all user scripts in DLLs
// Exports RegisterScripts function that the engine calls
// Scripts auto-register via REGISTER_USER_SCRIPT macro

#include "UserScriptInterface.h"
#include <iostream>

// Forward declaration
namespace ENGINE
{
    class ScriptRegistry;
}

// Export the main registration function
extern "C" void RegisterScripts(ENGINE::ScriptRegistry* registry)
{
    if (!registry)
    {
        std::cerr << "RegisterScripts: Invalid ScriptRegistry pointer!" << std::endl;
        return;
    }

    std::cout << "RegisterScripts: Auto-registering all scripts from UserScripts.dll" << std::endl;

    auto& registrationFunctions = UserScriptRegistration::GetRegistrationFunctions();
    
    if (registrationFunctions.empty())
    {
        std::cout << "RegisterScripts: No scripts found" << std::endl;
        return;
    }

    for (auto func : registrationFunctions)
    {
        if (func)
        {
            func(registry);
        }
    }

    std::cout << "RegisterScripts: Registered " << registrationFunctions.size() << " script(s)" << std::endl;
}
