#pragma once

#include "Script.h"
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>
#include <functional>

namespace ENGINE
{
    /**
     * @brief Registry for managing script instances, maps script type names to script factory functions or instances
     */
    class ScriptRegistry
    {
    public:
        static ScriptRegistry& GetInstance();

        /**
         * @brief Delete copy constructor
         */
        ScriptRegistry(const ScriptRegistry&) = delete;
        /**
         * @brief Delete assignment operator
         */
        ScriptRegistry& operator=(const ScriptRegistry&) = delete;

        /**
         * @brief Script factory function type
         */
        using ScriptFactory = std::function<std::shared_ptr<Script>()>;
        /**
         * @brief Register script type with factory function
         */
        inline void RegisterScript(const std::string& name, ScriptFactory factory)
        {
            m_scriptFactories[name] = factory;
        }

        /**
         * @brief Unregister script type
         */
        void UnregisterScript(const std::string& name);

        /**
         * @brief Create script instance by name
         */
        std::shared_ptr<Script> CreateScript(const std::string& name);

        /**
         * @brief Check if script is registered
         */
        bool HasScript(const std::string& name) const;

        /**
         * @brief Get all registered script names
         */
        std::vector<std::string> GetAllScriptNames() const;

    private:
        ScriptRegistry() = default;
        ~ScriptRegistry()
        {
            for (auto& pair : m_scriptFactories)
            {
                pair.second = nullptr;
            }
            m_scriptFactories.clear();
        }

        std::unordered_map<std::string, ScriptFactory> m_scriptFactories;
    };
}
