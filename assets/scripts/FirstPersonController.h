#pragma once

// First Person Controller script header
// This script handles first-person camera movement and rotation

#include "UserScriptInterface.h"

namespace ENGINE
{
    /**
     * @brief First-person controller script for camera movement and rotation
     * 
     * This script should be attached directly to the camera GameObject with a CameraComponent.
     * 
     * Controls:
     * - W/A/S/D: Move forward/left/backward/right relative to camera facing direction
     * - SHIFT: Sprint (increases movement speed)
     * - Mouse: Look around (left/right rotates yaw, up/down rotates pitch)
     */
    class FirstPersonController : public Script
    {
    public:
        FirstPersonController();
        virtual ~FirstPersonController() = default;

        virtual void OnStart() override;
        virtual void OnUpdate(float deltaTime) override;
        virtual void OnDestroy() override;

    private:
        // Movement speeds
        float m_walkSpeed = 5.0f;
        float m_sprintSpeed = 8.0f;
        float m_mouseSensitivity = 0.1f;

        // Cached component references
        std::shared_ptr<TransformComponent> m_transform;
        std::shared_ptr<TransformComponent> m_collecterTransform;
        std::weak_ptr<InputManager> m_inputManager;
    };
}
