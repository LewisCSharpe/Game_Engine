// Central registration file for all user scripts in DLLs
// This file exports the RegisterScripts function that the engine calls
// All scripts are automatically discovered via the REGISTER_USER_SCRIPT macro
//
// This file is compiled into the user scripts DLL, not the engine.
// It's located in assets/scripts/ScriptBuilding/ for build organization

// Include UserScriptInterface.h from engine source
// In standalone builds, this will be resolved via include paths in CMakeLists.txt
#include "UserScriptInterface.h"
#include <iostream>

// Forward declaration
namespace ENGINE
{
    class ScriptRegistry;
}

// Export the main registration function
// This is the ONLY function exported from the DLL
// It automatically calls all scripts that registered themselves via REGISTER_USER_SCRIPT
extern "C" void RegisterScripts(ENGINE::ScriptRegistry* registry)
{
    if (!registry)
    {
        std::cerr << "RegisterScripts: Invalid ScriptRegistry pointer!" << std::endl;
        return;
    }

    std::cout << "RegisterScripts: Auto-registering all scripts from UserScripts.dll" << std::endl;

    // Get all registration functions that scripts added themselves to
    auto& registrationFunctions = UserScriptRegistration::GetRegistrationFunctions();
    
    if (registrationFunctions.empty())
    {
        std::cout << "RegisterScripts: No scripts found (no scripts used REGISTER_USER_SCRIPT macro)" << std::endl;
        return;
    }

    // Call all registration functions
    for (auto func : registrationFunctions)
    {
        if (func)
        {
            func(registry);
        }
    }

    std::cout << "RegisterScripts: Registered " << registrationFunctions.size() << " script(s) successfully" << std::endl;
}
