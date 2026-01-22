#include "RigidbodyComponent.h"
#include "BoxColliderComponent.h"
#include "GameObject.h"
#include <algorithm>

namespace ENGINE
{
    RigidbodyComponent::RigidbodyComponent()
        : m_mass(1.0f)
        , m_useGravity(true)
        , m_velocity(0.0f, 0.0f, 0.0f)
        , m_initialVelocity(0.0f, 0.0f, 0.0f)
        , m_force(0.0f, 0.0f, 0.0f)
        , m_restitution(0.3f)
        , m_friction(0.2f)
    {
    }

    RigidbodyComponent::RigidbodyComponent(float mass, bool useGravity)
        : m_mass(mass)
        , m_useGravity(useGravity)
        , m_velocity(0.0f, 0.0f, 0.0f)
        , m_initialVelocity(0.0f, 0.0f, 0.0f)
        , m_force(0.0f, 0.0f, 0.0f)
        , m_restitution(0.3f)
        , m_friction(0.2f)
    {
        SetMass(mass);
    }

    void RigidbodyComponent::OnStart()
    {
        // Initialize velocity from initial velocity (set in editor)
        m_velocity = m_initialVelocity;
        m_force = glm::vec3(0.0f);
    }

    void RigidbodyComponent::SetMass(float mass)
    {
        // Ensure mass is positive and not zero
        m_mass = std::max(0.001f, mass);
    }

    void RigidbodyComponent::AddForce(const glm::vec3& force)
    {
        m_force += force;
    }

    void RigidbodyComponent::AddImpulse(const glm::vec3& impulse)
    {
        if (m_mass > 0.0f)
        {
            m_velocity += impulse / m_mass;
        }
    }

    void RigidbodyComponent::ClearForces()
    {
        m_force = glm::vec3(0.0f);
    }

    bool RigidbodyComponent::HasCollider() const
    {
        return GetCollider() != nullptr;
    }

    std::shared_ptr<BoxColliderComponent> RigidbodyComponent::GetCollider() const
    {
        auto parent = GetParent().lock();
        if (parent)
        {
            if (auto gameObject = std::dynamic_pointer_cast<GameObject>(parent))
            {
                return gameObject->GetComponent<BoxColliderComponent>();
            }
        }
        return nullptr;
    }

    std::shared_ptr<TransformComponent> RigidbodyComponent::GetTransform() const
    {
        auto parent = GetParent().lock();
        if (parent)
        {
            if (auto gameObject = std::dynamic_pointer_cast<GameObject>(parent))
            {
                return gameObject->GetComponent<TransformComponent>();
            }
        }
        return nullptr;
    }
}
