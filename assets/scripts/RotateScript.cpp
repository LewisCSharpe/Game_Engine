#include "RotateScript.h"
#include "UserScriptInterface.h"
#include "GameObject.h"
#include "TransformComponent.h"
#include <glm/glm.hpp>
#include <iostream>

namespace ENGINE
{
    RotateScript::RotateScript()
        : m_rotationSpeed(50.0f)
    {
    }

    void RotateScript::OnUpdate(float deltaTime)
    {
        auto gameObject = GetGameObject();

        auto transform = gameObject->GetComponent<TransformComponent>();

        float currentYaw = transform->GetYaw();
        currentYaw += m_rotationSpeed * deltaTime;
        
        if (currentYaw >= 360.0f)
        {
            currentYaw -= 360.0f;
        }
        else if (currentYaw < 0.0f)
        {
            currentYaw += 360.0f;
        }
        
        transform->SetYaw(currentYaw);
    }
}

REGISTER_USER_SCRIPT(ENGINE::RotateScript, "RotateScript", RotateScript)
