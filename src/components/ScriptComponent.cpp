#include "ScriptComponent.h"
#include "Script.h"
#include "ScriptRegistry.h"
#include "GameObject.h"
#include <iostream>

namespace ENGINE
{
    ScriptComponent::ScriptComponent()
        : m_scriptTypeName("")
    {
    }

    ScriptComponent::ScriptComponent(const std::string& scriptTypeName)
        : m_scriptTypeName(scriptTypeName)
    {
    }

    void ScriptComponent::SetScriptTypeName(const std::string& scriptTypeName)
    {
        if (m_scriptTypeName != scriptTypeName)
        {
            m_scriptTypeName = scriptTypeName;
            UpdateScriptInstance();
        }
    }

    void ScriptComponent::OnStart()
    {
        UpdateScriptInstance();
        if (m_scriptInstance)
        {
            m_scriptInstance->OnStart();
        }
    }

    void ScriptComponent::OnUpdate(float deltaTime)
    {
        if (!m_scriptInstance)
        {
            UpdateScriptInstance();
        }
        
        if (m_scriptInstance)
        {
            m_scriptInstance->OnUpdate(deltaTime);
        }
    }

    void ScriptComponent::OnDestroy()
    {
        if (m_scriptInstance)
        {
            m_scriptInstance->OnDestroy();
            m_scriptInstance.reset();
        }
    }

    void ScriptComponent::UpdateScriptInstance()
    {
        // Destroy old instance if it exists
        if (m_scriptInstance)
        {
            m_scriptInstance->OnDestroy();
            m_scriptInstance.reset();
        }

        // Create new instance if script type name is set
        if (!m_scriptTypeName.empty())
        {
            auto& registry = ScriptRegistry::GetInstance();
            if (registry.HasScript(m_scriptTypeName))
            {
                m_scriptInstance = registry.CreateScript(m_scriptTypeName);
                if (m_scriptInstance)
                {
                    // Set the GameObject reference
                    auto parent = GetParent();
                    if (auto gameObject = std::dynamic_pointer_cast<GameObject>(parent.lock()))
                    {
                        m_scriptInstance->SetGameObject(gameObject);
                    }
                }
            }
            else
            {
                std::cerr << "ScriptComponent: Script '" << m_scriptTypeName << "' not found in registry" << std::endl;
            }
        }
    }
}
