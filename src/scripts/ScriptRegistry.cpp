#include "ScriptRegistry.h"
#include <algorithm>

namespace ENGINE
{
    ScriptRegistry& ScriptRegistry::GetInstance()
    {
        static ScriptRegistry instance;
        return instance;
    }

    void ScriptRegistry::RegisterScript(const std::string& name, ScriptFactory factory)
    {
        m_scriptFactories[name] = factory;
        std::cout << "ScriptRegistry: Registered script '" << name << "'" << std::endl;
    }

    void ScriptRegistry::UnregisterScript(const std::string& name)
    {
        auto it = m_scriptFactories.find(name);
        if (it != m_scriptFactories.end())
        {
            // Clear the factory function before erasing to ensure any captured
            // references to DLL code are released before the DLL is unloaded
            it->second = nullptr;
            m_scriptFactories.erase(it);
            std::cout << "ScriptRegistry: Unregistered script '" << name << "'" << std::endl;
        }
    }

    std::shared_ptr<Script> ScriptRegistry::CreateScript(const std::string& name)
    {
        auto it = m_scriptFactories.find(name);
        if (it != m_scriptFactories.end())
        {
            return it->second();
        }
        return nullptr;
    }

    bool ScriptRegistry::HasScript(const std::string& name) const
    {
        return m_scriptFactories.find(name) != m_scriptFactories.end();
    }

    std::vector<std::string> ScriptRegistry::GetAllScriptNames() const
    {
        std::vector<std::string> names;
        names.reserve(m_scriptFactories.size());
        for (const auto& pair : m_scriptFactories)
        {
            names.push_back(pair.first);
        }
        std::sort(names.begin(), names.end());
        return names;
    }
}
