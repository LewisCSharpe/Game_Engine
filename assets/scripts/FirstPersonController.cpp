#include "FirstPersonController.h"
#include "UserScriptInterface.h"
#include "EngineAPI.h"
#include "GameObject.h"
#include "TransformComponent.h"
#include "CameraComponent.h"
#include "InputManager.h"
#include <glm/glm.hpp>
#include <iostream>

namespace ENGINE
{
    FirstPersonController::FirstPersonController()
        : m_walkSpeed(7.0f),
        m_sprintSpeed(11.0f),
        m_mouseSensitivity(0.3f)
    {
    }

    void FirstPersonController::OnDestroy()
    {
        auto inputManager = API::GetInputManager();

        if (auto inputMgr = m_inputManager.lock())
        {
            API::InputSetMouseLock(inputMgr, false);
            API::ShowCursor(true);
        }
    }

    void FirstPersonController::OnStart()
    {
        auto gameObject = GetGameObject();
        m_transform = gameObject->GetComponent<TransformComponent>();

        m_collecterTransform = gameObject->GetParent()->GetComponent<TransformComponent>();


        glm::vec3 initialPos = m_transform->GetPosition();
        glm::vec3 initialRot = m_transform->GetRotation();

        auto inputManager = API::GetInputManager();
        if (inputManager)
        {
            m_inputManager = inputManager;
        }
        else
        {
            return;
        }

        // lock mouse and hide cursor if game is running
        if (API::IsRunning())
        {
            if (auto inputMgr = m_inputManager.lock())
            {
                API::InputSetMouseLock(inputMgr, true);
                API::ShowCursor(false);
            }
        }
        
    }

    void FirstPersonController::OnUpdate(float deltaTime)
    {
        bool isRunning = API::IsRunning();
        if (!isRunning)
        {
            if (auto inputMgr = m_inputManager.lock())
            {
                API::InputSetMouseLock(inputMgr, false);
                API::ShowCursor(true);
            }
            return;
        }

        auto inputMgr = m_inputManager.lock();

        API::InputSetMouseLock(inputMgr, true);
        API::ShowCursor(false);

        if (API::InputGetMouseMove(inputMgr))
        {
            int mouseX, mouseY;
            API::InputGetMouseXY(inputMgr, mouseX, mouseY);

            float yawDelta = -mouseX * m_mouseSensitivity;
            float currentYaw = m_transform->GetYaw();
            float newYaw = currentYaw + yawDelta;
            m_transform->SetYaw(newYaw);

            float pitchDelta = -mouseY * m_mouseSensitivity;
            float currentPitch = m_transform->GetPitch();
            float newPitch = currentPitch + pitchDelta;

            if (newPitch > 89.0f) newPitch = 89.0f;
            if (newPitch < -89.0f) newPitch = -89.0f;
            
            m_transform->SetPitch(newPitch);
            
        }

        glm::vec3 movement(0.0f);
        bool wPressed = API::InputGetKeyDown(inputMgr, "W") || API::InputGetKeyDown(inputMgr, "w");
        bool sPressed = API::InputGetKeyDown(inputMgr, "S") || API::InputGetKeyDown(inputMgr, "s");
        bool aPressed = API::InputGetKeyDown(inputMgr, "A") || API::InputGetKeyDown(inputMgr, "a");
        bool dPressed = API::InputGetKeyDown(inputMgr, "D") || API::InputGetKeyDown(inputMgr, "d");
        bool shiftPressed = API::InputGetKeyDown(inputMgr, "SHIFT");
        float currentSpeed = shiftPressed ? m_sprintSpeed : m_walkSpeed;

        glm::vec3 forward = API::TransformGetForward(m_transform);
        glm::vec3 right = API::TransformGetRight(m_transform);
        
        glm::vec3 forwardFlat = glm::normalize(glm::vec3(forward.x, 0.0f, forward.z));
        glm::vec3 rightFlat = glm::normalize(glm::vec3(right.x, 0.0f, right.z));

        if (wPressed)
        {
            movement += forwardFlat;
        }
        if (sPressed)
        {
            movement -= forwardFlat;
        }
        if (aPressed)
        {
            movement -= rightFlat;
        }
        if (dPressed)
        {
            movement += rightFlat;
        }
        if (glm::length(movement) > 0.0f)
        {
            movement = glm::normalize(movement) * currentSpeed * deltaTime;
            glm::vec3 currentPos = m_transform->GetPosition();
            glm::vec3 collecterCurrent = m_collecterTransform->GetPosition();

            glm::vec3 newPos = currentPos + movement;

            m_transform->SetPosition(newPos);
            
            m_collecterTransform->SetPosition(glm::vec3(newPos.x, collecterCurrent.y, newPos.z));
        }
    }
}

REGISTER_USER_SCRIPT(ENGINE::FirstPersonController, "FirstPersonController", FirstPersonController)
