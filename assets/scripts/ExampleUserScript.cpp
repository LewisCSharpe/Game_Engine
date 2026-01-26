#include "ExampleUserScript.h"
#include "UserScriptInterface.h"
#include "GameObject.h"
#include "TransformComponent.h"
#include <glm/glm.hpp>
#include <iostream>

namespace ENGINE
{
    ExampleUserScript::ExampleUserScript()
        : m_speed(5.0f)
    {
    }

    void ExampleUserScript::OnStart()
    {
        std::cout << "ExampleUserScript::OnStart() called" << std::endl;
    }

    void ExampleUserScript::OnUpdate(float deltaTime)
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

        // Move forward along the Z axis
        glm::vec3 position = transform->GetPosition();
        position.z += m_speed * deltaTime;
        transform->SetPosition(position);
    }
}
REGISTER_USER_SCRIPT(ENGINE::ExampleUserScript, "ExampleUserScript", ExampleUserScript)
