#pragma once

/**
 * @file UserScriptInterface.h
 * @brief Interface header for user scripts compiled as DLLs
 * 
 * This header should be included by user scripts in assets/scripts.
 * It provides the necessary includes and defines the auto-registration interface.
 * 
 * User scripts should:
 * 1. Include this header
 * 2. Inherit from ENGINE::Script
 * 3. Use REGISTER_USER_SCRIPT macro to auto-register
 * 
 * Example:
 * 
 * #include "UserScriptInterface.h"
 * 
 * namespace ENGINE
 * {
 *     class MyScript : public Script
 *     {
 *         void OnStart() override { }
 *         void OnUpdate(float deltaTime) override { }
 *     };
 * }
 * 
 * // Auto-register the script (must be at global scope, outside namespace)
 * REGISTER_USER_SCRIPT(ENGINE::MyScript, "MyScript", MyScript)
 */

#include "Script.h"
#include "ScriptRegistry.h"
#include "EngineAPI.h"
#include <memory>
#include <functional>
#include <vector>
#include <string>

// Forward declarations for common engine types
namespace ENGINE
{
    class ScriptRegistry;
    class GameObject;
    class TransformComponent;
    class CameraComponent;
    class InputManager;
}

// Global registration system for user scripts
// This allows scripts to auto-register themselves without hardcoding in assets/scripts/ScriptBuilding/RegisterScripts.cpp
namespace UserScriptRegistration
{
    // Type for a registration function
    using RegistrationFunction = void(*)(ENGINE::ScriptRegistry*);
    
    // Global list of all registration functions
    // Scripts add themselves to this list via the REGISTER_USER_SCRIPT macro
    inline std::vector<RegistrationFunction>& GetRegistrationFunctions()
    {
        static std::vector<RegistrationFunction> functions;
        return functions;
    }
    
    // Helper to register a script type
    template<typename ScriptType>
    void RegisterScriptType(ENGINE::ScriptRegistry* registry, const std::string& name)
    {
        if (registry)
        {
            registry->RegisterScript(name, []() 
                { return std::make_shared<ScriptType>(); });
        }
    }
}

// Macro to auto-register a user script
// Usage: REGISTER_USER_SCRIPT(ENGINE::MyScript, "MyScript", MyScript)
// Parameters:
//   ScriptType: Full type name including namespace (e.g., ENGINE::MyScript)
//   ScriptName: String name for registration (e.g., "MyScript")
//   Identifier: C++ identifier name for internal use (e.g., MyScript - no quotes, no namespace)
// Must be used at global scope (outside any namespace)
// The script will be automatically registered when the DLL loads
#define REGISTER_USER_SCRIPT(ScriptType, ScriptName, Identifier) \
    namespace UserScriptRegistration_##Identifier { \
        void Register_##Identifier(ENGINE::ScriptRegistry* registry) { \
            UserScriptRegistration::RegisterScriptType<ScriptType>(registry, ScriptName); \
        } \
        struct AutoRegistrar { \
            AutoRegistrar() { \
                UserScriptRegistration::GetRegistrationFunctions().push_back(Register_##Identifier); \
            } \
        }; \
        static AutoRegistrar g_autoRegistrar; \
    }
