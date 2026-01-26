// First Person Controller script implementation
// Handles first-person camera movement and rotation

#include "FirstPersonController.h"
#include "UserScriptInterface.h"
#include "EngineAPI.h"
// Include headers needed for template instantiation and direct method calls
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
        if (!gameObject)
        {
            return;
        }

        // Get transform component directly (like ExampleUserScript)
        m_transform = gameObject->GetComponent<TransformComponent>();
        if (!m_transform)
        {
            return;
        }

        m_collecterTransform = gameObject->GetParent()->GetComponent<TransformComponent>();
        if (!m_collecterTransform)
        {
            return;
        }

        // Verify camera component exists
        if (!gameObject->HasComponent<CameraComponent>())
        {
        }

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

        // Lock mouse and hide cursor if game is running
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
        // Check if game is running - unlock cursor if not
        bool isRunning = API::IsRunning();
        if (!isRunning)
        {
            // Unlock mouse and show cursor when not running
            if (auto inputMgr = m_inputManager.lock())
            {
                API::InputSetMouseLock(inputMgr, false);
                API::ShowCursor(true);
            }
            return;
        }

        // Validate transform
        if (!m_transform)
        {
            return;
        }

        auto inputMgr = m_inputManager.lock();
        if (!inputMgr)
        {
            return;
        }

        // Ensure mouse is locked and cursor is hidden while running
        API::InputSetMouseLock(inputMgr, true);
        API::ShowCursor(false);

        // Handle mouse look
        if (API::InputGetMouseMove(inputMgr))
        {
            int mouseX, mouseY;
            API::InputGetMouseXY(inputMgr, mouseX, mouseY);
            
            
            // Rotate camera on Y axis (yaw) - left/right mouse movement
            float yawDelta = -mouseX * m_mouseSensitivity;
            float currentYaw = m_transform->GetYaw();
            float newYaw = currentYaw + yawDelta;
            m_transform->SetYaw(newYaw);
            

            // Rotate camera on X axis (pitch) - up/down mouse movement
            // Moving mouse up should pitch up (negative Y motion)
            float pitchDelta = -mouseY * m_mouseSensitivity;
            float currentPitch = m_transform->GetPitch();
            float newPitch = currentPitch + pitchDelta;
            
            // Clamp pitch to prevent gimbal lock (-89 to 89 degrees)
            if (newPitch > 89.0f) newPitch = 89.0f;
            if (newPitch < -89.0f) newPitch = -89.0f;
            
            m_transform->SetPitch(newPitch);
            
        }

        // Handle movement
        glm::vec3 movement(0.0f);
        bool wPressed = API::InputGetKeyDown(inputMgr, "W") || API::InputGetKeyDown(inputMgr, "w");
        bool sPressed = API::InputGetKeyDown(inputMgr, "S") || API::InputGetKeyDown(inputMgr, "s");
        bool aPressed = API::InputGetKeyDown(inputMgr, "A") || API::InputGetKeyDown(inputMgr, "a");
        bool dPressed = API::InputGetKeyDown(inputMgr, "D") || API::InputGetKeyDown(inputMgr, "d");
        bool shiftPressed = API::InputGetKeyDown(inputMgr, "SHIFT");
        
        
        // Check for sprint
        float currentSpeed = shiftPressed ? m_sprintSpeed : m_walkSpeed;

        // Get camera's forward and right vectors for movement direction
        // Use API functions to get forward/right vectors (they're not inline)
        glm::vec3 forward = API::TransformGetForward(m_transform);
        glm::vec3 right = API::TransformGetRight(m_transform);
        
        // Flatten forward and right vectors to horizontal plane (remove Y component for movement)
        glm::vec3 forwardFlat = glm::normalize(glm::vec3(forward.x, 0.0f, forward.z));
        glm::vec3 rightFlat = glm::normalize(glm::vec3(right.x, 0.0f, right.z));

        // W - Move forward
        if (wPressed)
        {
            movement += forwardFlat;
        }
        
        // S - Move backward
        if (sPressed)
        {
            movement -= forwardFlat;
        }
        
        // A - Move left
        if (aPressed)
        {
            movement -= rightFlat;
        }
        
        // D - Move right
        if (dPressed)
        {
            movement += rightFlat;
        }

        // Normalize diagonal movement and apply speed
        if (glm::length(movement) > 0.0f)
        {
            movement = glm::normalize(movement) * currentSpeed * deltaTime;
            // Use direct transform methods like ExampleUserScript
            glm::vec3 currentPos = m_transform->GetPosition();
            glm::vec3 collecterCurrent = m_collecterTransform->GetPosition();

            glm::vec3 newPos = currentPos + movement;

            m_transform->SetPosition(newPos);
            
            m_collecterTransform->SetPosition(glm::vec3(newPos.x, collecterCurrent.y, newPos.z));
        }
    }
}

// Auto-register this script (must be at global scope, outside namespace)
REGISTER_USER_SCRIPT(ENGINE::FirstPersonController, "FirstPersonController", FirstPersonController)
