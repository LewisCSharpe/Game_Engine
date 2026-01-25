#pragma once

#include "Script.h"
#include "ScriptRegistry.h"
#include "ResourceManager.h"
#include <memory>
#include <string>

namespace ENGINE
{
    /**
     * @brief Helper macro and functions for built-in script registration
     * 
     * NOTE: This is for scripts compiled directly into the engine.
     * For user scripts, use the dynamic loading system (see assets/scripts/).
     * User scripts should export RegisterScripts() function instead.
     * 
     * Scripts use REGISTER_SCRIPT macro to register themselves at static initialization time.
     */
    
    // Helper function to register a script with both ScriptRegistry and ResourceManager
    template<typename ScriptType>
    void RegisterScriptType(const std::string& name)
    {
        auto& scriptRegistry = ScriptRegistry::GetInstance();
        auto& resourceManager = ResourceManager::GetInstance();
        
        // Register factory function with ScriptRegistry
        scriptRegistry.RegisterScript(name, []() {
            return std::make_shared<ScriptType>();
        });
        
        // Register instance with ResourceManager (for queries)
        resourceManager.RegisterScript(name, std::make_shared<ScriptType>());
    }
    
    // Macro to register a built-in script type (compiled into engine)
    // Usage: REGISTER_SCRIPT(MyBuiltInScript, "MyBuiltInScript")
    // Note: This macro must be used inside the ENGINE namespace
    // For user scripts, use the DLL export pattern instead (see assets/scripts/)
    #define REGISTER_SCRIPT(ScriptType, ScriptName) \
        namespace ScriptRegistration_##ScriptType { \
            struct Registrar { \
                Registrar() { \
                    RegisterScriptType<ScriptType>(ScriptName); \
                } \
            }; \
            static Registrar g_registrar; \
        }
}
