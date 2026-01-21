#pragma once

#include "Script.h"
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>
#include <functional>
#include <iostream>

namespace ENGINE
{
    /**
     * @brief Registry for managing script instances
     * Maps script type names to script factory functions or instances
     */
    class ScriptRegistry
    {
    public:
        static ScriptRegistry& GetInstance();

        // Delete copy constructor and assignment operator
        ScriptRegistry(const ScriptRegistry&) = delete;
        ScriptRegistry& operator=(const ScriptRegistry&) = delete;

        // Register a script type with a factory function
        // The factory function creates a new instance of the script
        // Note: Made virtual so DLLs can call it through pointers without linking
        using ScriptFactory = std::function<std::shared_ptr<Script>()>;
        virtual void RegisterScript(const std::string& name, ScriptFactory factory);

        // Unregister a script type
        // Important: Call this before unloading DLLs to prevent access violations
        void UnregisterScript(const std::string& name);

        // Create a new instance of a script by name
        std::shared_ptr<Script> CreateScript(const std::string& name);

        // Check if a script is registered
        bool HasScript(const std::string& name) const;

        // Get all registered script names
        std::vector<std::string> GetAllScriptNames() const;

    private:
        ScriptRegistry() = default;
        ~ScriptRegistry() = default;

        std::unordered_map<std::string, ScriptFactory> m_scriptFactories;
    };
}
