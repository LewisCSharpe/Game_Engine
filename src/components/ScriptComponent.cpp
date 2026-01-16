#include "ScriptComponent.h"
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

    void ScriptComponent::OnUpdate(float deltaTime)
    {
        // Placeholder - script execution will be implemented later
        // This will look up the script type by name and execute its Update() method
        // For example, RotateScript would rotate the TransformComponent
    }
}
