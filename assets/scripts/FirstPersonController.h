#pragma once

#include "UserScriptInterface.h"

namespace ENGINE
{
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

        std::shared_ptr<TransformComponent> m_transform;
        std::shared_ptr<TransformComponent> m_collecterTransform;
        std::weak_ptr<InputManager> m_inputManager;
    };
}
