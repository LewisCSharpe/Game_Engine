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
                m_physicsComponent = gameObject->GetComponent<PhysicsComponent>();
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
        auto physics = m_physicsComponent.lock();
        auto transform = m_transformComponent.lock();

        if (!input || !physics || !transform) return;

        // Get movement input
        glm::vec3 movement = input->GetMovementInput();

        if (glm::length(movement) > 0.0f)
        {
            // Convert 2D input to 3D movement (XZ plane)
            glm::vec3 moveDirection = glm::normalize(glm::vec3(movement.x, 0.0f, movement.z));

            // Apply movement force
            glm::vec3 force = moveDirection * m_moveSpeed * physics->GetMass();
            physics->AddForce(force);

            // Rotate to face movement direction
            if (glm::length(moveDirection) > 0.1f)
            {
                float targetYaw = glm::degrees(atan2(moveDirection.x, moveDirection.z));
                glm::vec3 currentRotation = transform->GetRotation();
                transform->SetRotation(glm::vec3(currentRotation.x, targetYaw, currentRotation.z));
            }
        }

        // Handle jumping
        if (input->GetJumpPressed() && m_isGrounded && m_currentJumpCooldown <= 0.0f)
        {
            physics->AddForce(glm::vec3(0.0f, m_jumpForce * physics->GetMass(), 0.0f));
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