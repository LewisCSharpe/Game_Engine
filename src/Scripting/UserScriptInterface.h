#pragma once

/**
 * Interface header for user scripts compiled as DLLs
 * This header should be included by user scripts in assets/scripts.
 * It provides the necessary includes and defines the auto registration interface.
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

namespace ENGINE
{
    class ScriptRegistry;
    class GameObject;
    class TransformComponent;
    class CameraComponent;
    class InputManager;
}

/**
* @brief Global registration system for user scripts
*/
namespace UserScriptRegistration
{
    using RegistrationFunction = void(*)(ENGINE::ScriptRegistry*);
    
    /**
    * @brief Global list of all registration functions, script added to this list using REGISTER_USER_SCRIPT macro
    */
    inline std::vector<RegistrationFunction>& GetRegistrationFunctions()
    {
        static std::vector<RegistrationFunction> functions;
        return functions;
    }
    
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

/**
* @brief Macro to auto-register a user script,
* Used at a global scope
*/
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
