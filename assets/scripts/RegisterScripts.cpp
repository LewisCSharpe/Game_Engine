// Central registration file for all user scripts in this DLL
// This file exports the RegisterScripts function that the engine calls

// Note: We include ScriptRegistry.h but don't link against the engine
// Method calls on the ScriptRegistry* pointer will work at runtime since
// both the DLL and engine are in the same process
#include "ScriptRegistry.h"
#include "RotateScript.h"
#include "ExampleUserScript.h"
#include <iostream>

// Forward declarations
namespace ENGINE
{
    class ScriptRegistry;
    
    // Internal registration functions (not exported)
    void RegisterRotateScript(ScriptRegistry* registry);
    void RegisterExampleUserScript(ScriptRegistry* registry);
}

// Export the main registration function
// This is the ONLY function exported from the DLL
// Note: ScriptRegistry is in the ENGINE namespace
extern "C" void RegisterScripts(ENGINE::ScriptRegistry* registry)
{
    if (!registry)
    {
        std::cerr << "RegisterScripts: Invalid ScriptRegistry pointer!" << std::endl;
        return;
    }

    std::cout << "RegisterScripts: Registering all scripts from UserScripts.dll" << std::endl;

    // Register all scripts in this DLL
    ENGINE::RegisterRotateScript(registry);
    ENGINE::RegisterExampleUserScript(registry);

    std::cout << "RegisterScripts: All scripts registered successfully" << std::endl;
}

// Internal registration functions
namespace ENGINE
{
    void RegisterRotateScript(ScriptRegistry* registry)
    {
        registry->RegisterScript("RotateScript", []() {
            return std::make_shared<RotateScript>();
        });
        std::cout << "  - Registered 'RotateScript'" << std::endl;
    }

    void RegisterExampleUserScript(ScriptRegistry* registry)
    {
        registry->RegisterScript("ExampleUserScript", []() {
            return std::make_shared<ExampleUserScript>();
        });
        std::cout << "  - Registered 'ExampleUserScript'" << std::endl;
    }
}
