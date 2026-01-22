#include "PlayerControllerComponent.h"
#include <iostream>

namespace ENGINE
{
    PlayerControllerComponent::PlayerControllerComponent()
        : m_moveSpeed(5.0f),
        m_jumpForce(10.0f),
        m_jumpCooldown(0.3f),
        m_currentJumpCooldown(0.0f),
        m_isGrounded(false)
    {
    }

    void PlayerControllerComponent::OnStart()
    {
        auto parent = GetParent().lock();
        if (parent)
        {
            auto gameObject = std::dynamic_pointer_cast<GameObject>(parent);
            if (gameObject)
            {
                m_inputComponent = gameObject->GetComponent<InputComponent>();
                m_rigidbodyComponent = gameObject->GetComponent<RigidbodyComponent>();
                m_transformComponent = gameObject->GetComponent<TransformComponent>();
            }
        }
    }

    void PlayerControllerComponent::OnUpdate(float deltaTime)
    {
        // Update jump cooldown
        if (m_currentJumpCooldown > 0.0f)
        {
            m_currentJumpCooldown -= deltaTime;
        }

        auto input = m_inputComponent.lock();
        auto rigidbody = m_rigidbodyComponent.lock();
        auto transform = m_transformComponent.lock();

        if (!input || !rigidbody || !transform) return;

        // Get movement input
        glm::vec3 movement = input->GetMovementInput();

        if (glm::length(movement) > 0.0f)
        {
            // Convert 2D input to 3D movement (XZ plane)
            glm::vec3 moveDirection = glm::normalize(glm::vec3(movement.x, 0.0f, movement.z));

            // Apply movement force
            glm::vec3 force = moveDirection * m_moveSpeed * rigidbody->GetMass();
            rigidbody->AddForce(force);

            // Rotate to face movement direction using local space rotation
            if (glm::length(moveDirection) > 0.1f)
            {
                float targetYaw = glm::degrees(atan2(moveDirection.x, moveDirection.z));
                // Preserve pitch and roll, only update yaw
                transform->SetYaw(targetYaw);
            }
        }

        // Handle jumping
        if (input->GetJumpPressed() && m_isGrounded && m_currentJumpCooldown <= 0.0f)
        {
            rigidbody->AddForce(glm::vec3(0.0f, m_jumpForce * rigidbody->GetMass(), 0.0f));
            m_currentJumpCooldown = m_jumpCooldown;
            m_isGrounded = false;
        }

        // Check if grounded (simplified)
        if (transform->GetPosition().y <= 0.1f)
        {
            m_isGrounded = true;
        }
    }
}