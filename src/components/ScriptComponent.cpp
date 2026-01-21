#include "ScriptComponent.h"
#include "Script.h"
#include "ScriptRegistry.h"
#include "GameObject.h"
#include "UIObject.h"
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
            try
            {
                m_scriptInstance->OnDestroy();
            }
            catch (...)
            {
                // DLL may have been unloaded, ignore errors during cleanup
            }
            m_scriptInstance.reset();
        }
    }

    void ScriptComponent::UpdateScriptInstance()
    {
        // Destroy old instance if it exists
        if (m_scriptInstance)
        {
            try
            {
                m_scriptInstance->OnDestroy();
            }
            catch (...)
            {
                // DLL may have been unloaded, ignore errors during cleanup
            }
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
                    // Set the appropriate reference based on parent type
                    auto parent = GetParent();
                    auto parentPtr = parent.lock();
                    if (parentPtr)
                    {
                        // Try GameObject first
                        if (auto gameObject = std::dynamic_pointer_cast<GameObject>(parentPtr))
                        {
                            m_scriptInstance->SetGameObject(gameObject);
                        }
                        // Then try UIObject
                        else if (auto uiObject = std::dynamic_pointer_cast<UIObject>(parentPtr))
                        {
                            m_scriptInstance->SetUIObject(uiObject);
                        }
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
