// RotateScript implementation
// This script is compiled as a DLL and loaded dynamically by the engine

#include "RotateScript.h"
#include "UserScriptInterface.h"
#include "GameObject.h"
#include "TransformComponent.h"
#include <glm/glm.hpp>
#include <iostream>

namespace ENGINE
{
    RotateScript::RotateScript()
        : m_rotationSpeed(90.0f)
    {
    }

    void RotateScript::OnStart()
    {
        // Script started - can initialize here if needed
    }

    void RotateScript::OnUpdate(float deltaTime)
    {
        auto gameObject = GetGameObject();
        if (!gameObject)
        {
            return;
        }

        auto transform = gameObject->GetComponent<TransformComponent>();
        if (!transform)
        {
            return;
        }

        // Rotate around Y axis
        glm::vec3 currentRotation = transform->GetRotation();
        currentRotation.y += m_rotationSpeed * deltaTime;
        
        // Keep rotation in 0-360 range
        if (currentRotation.y >= 360.0f)
        {
            currentRotation.y -= 360.0f;
        }
        
        transform->SetRotation(currentRotation);
    }
}

// Auto-register this script (must be at global scope, outside namespace)
REGISTER_USER_SCRIPT(ENGINE::RotateScript, "RotateScript", RotateScript)
