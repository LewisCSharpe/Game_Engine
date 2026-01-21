/**
 * @file RegisterScripts.cpp
 * @brief DLL export functions for user scripts compiled into UserScripts.dll
 * 
 * PURPOSE:
 * This file is compiled INTO the UserScripts.dll (not the main engine executable).
 * It exports two functions that the engine calls when loading the DLL:
 * 
 * 1. RegisterScripts() - Called by ScriptLoader to register all user scripts in this DLL
 *    - Collects all scripts that auto-registered via REGISTER_USER_SCRIPT macro
 *    - Passes them to the engine's ScriptRegistry
 * 
 * 2. RegisterEngineAPI() - Called by ScriptLoader to provide engine function pointers
 *    - Allows scripts to call engine functions without linking issues
 *    - Sets up the function pointer table in the DLL's EngineAPI instance
 * 
 * HOW IT WORKS:
 * - User scripts use REGISTER_USER_SCRIPT macro at static initialization time
 * - This macro adds a registration function to UserScriptRegistration::GetRegistrationFunctions()
 * - When the engine loads the DLL, it calls RegisterScripts(), which iterates through
 *   all registered functions and calls them with the ScriptRegistry pointer
 * 
 * LOCATION:
 * - Source: assets/scripts/ScriptBuilding/RegisterScripts.cpp
 * - Compiled into: UserScripts.dll (in ScriptBuilding folder)
 * - NOT part of the main engine executable
 */

#include "UserScriptInterface.h"
#include <iostream>

namespace ENGINE
{
    class ScriptRegistry;
}

/**
 * @brief Exported function called by the engine when loading UserScripts.dll
 * 
 * This function is called by ScriptLoader::RegisterScriptsFromDLL() after the DLL is loaded.
 * It iterates through all scripts that registered themselves via REGISTER_USER_SCRIPT
 * and registers them with the engine's ScriptRegistry.
 * 
 * @param registry Pointer to the engine's ScriptRegistry instance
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
 * 
 * This function is called by ScriptLoader::RegisterEngineAPIInDLL() after the DLL is loaded.
 * It receives a struct of function pointers from the engine and stores them in the DLL's
 * EngineAPI instance, allowing scripts to call engine functions without linking issues.
 * 
 * @param functions Pointer to the engine's function pointer table
 */
extern "C" void RegisterEngineAPI(const ENGINE::Engine::EngineAPIFunctions* functions)
{
    if (!functions)
    {
        std::cerr << "RegisterEngineAPI: Received NULL function pointer!" << std::endl;
        return;
    }

    // Set the function pointers in this DLL's instance
    ENGINE::Engine::GetEngineAPIFunctions() = *functions;
}
