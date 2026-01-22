#pragma once

#include "Component.h"
#include "GameObject.h"
#include "InputComponent.h"
#include "RigidbodyComponent.h"
#include "TransformComponent.h"
#include <glm/glm.hpp>

namespace ENGINE
{
    /**
     * @brief Player controller component for character movement
     */
    class PlayerControllerComponent : public Component
    {
    public:
        PlayerControllerComponent();

        virtual void OnStart() override;
        virtual void OnUpdate(float deltaTime) override;

        // Movement properties
        void SetMoveSpeed(float speed) { m_moveSpeed = speed; }
        void SetJumpForce(float force) { m_jumpForce = force; }
        void SetGrounded(bool grounded) { m_isGrounded = grounded; }

        float GetMoveSpeed() const { return m_moveSpeed; }
        float GetJumpForce() const { return m_jumpForce; }
        bool IsGrounded() const { return m_isGrounded; }

    private:
        std::weak_ptr<InputComponent> m_inputComponent;
        std::weak_ptr<RigidbodyComponent> m_rigidbodyComponent;
        std::weak_ptr<TransformComponent> m_transformComponent;

        float m_moveSpeed;
        float m_jumpForce;
        float m_jumpCooldown;
        float m_currentJumpCooldown;
        bool m_isGrounded;
    };
}
