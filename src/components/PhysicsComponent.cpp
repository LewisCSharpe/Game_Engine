#include "PhysicsComponent.h"
#include <iostream>

namespace ENGINE
{
    PhysicsComponent::PhysicsComponent()
        : m_type(DYNAMIC),
        m_position(0.0f),
        m_previousPosition(0.0f),
        m_velocity(0.0f),
        m_acceleration(0.0f, -9.8f, 0.0f), // Default gravity
        m_force(0.0f),
        m_angularVelocity(0.0f),
        m_angularMomentum(0.0f),
        m_orientation(glm::quat(1.0f, 0.0f, 0.0f, 0.0f)),
        m_mass(1.0f),
        m_boundingRadius(1.0f),
        m_elasticity(0.5f),
        m_friction(0.2f),
        m_damping(0.99f),
        m_inertiaType("solid"),
        m_integrationMethod(VERLET),
        m_planeHeight(0.0f)
    {
        UpdateInertiaTensor();
    }

    PhysicsComponent::PhysicsComponent(PhysicsType type)
        : m_type(type),
        m_position(0.0f),
        m_previousPosition(0.0f),
        m_velocity(0.0f),
        m_acceleration(0.0f, -9.8f, 0.0f),
        m_force(0.0f),
        m_angularVelocity(0.0f),
        m_angularMomentum(0.0f),
        m_orientation(glm::quat(1.0f, 0.0f, 0.0f, 0.0f)),
        m_mass(type == STATIC ? 0.0f : 1.0f),
        m_boundingRadius(1.0f),
        m_elasticity(0.5f),
        m_friction(0.2f),
        m_damping(0.99f),
        m_inertiaType("solid"),
        m_integrationMethod(VERLET),
        m_planeHeight(0.0f)
    {
        if (type == STATIC)
        {
            m_mass = 0.0f; // Infinite mass for static objects
        }
        UpdateInertiaTensor();
    }

    void PhysicsComponent::OnStart()
    {
        m_previousPosition = m_position;
    }

    void PhysicsComponent::OnUpdate(float deltaTime)
    {
        if (m_type != DYNAMIC || m_mass <= 0.0f) return;

        // Apply gravity
        AddForce(glm::vec3(0.0f, -9.8f * m_mass, 0.0f));

        // Apply damping
        ApplyDamping(deltaTime);

        // Integrate based on selected method
        switch (m_integrationMethod)
        {
        case EULER:
            IntegrateEuler(deltaTime);
            break;
        case RK2:
            IntegrateRK2(deltaTime);
            break;
        case RK4:
            IntegrateRK4(deltaTime);
            break;
        case VERLET:
            IntegrateVerlet(deltaTime);
            break;
        }

        // Ground plane collision
        if (m_position.y - m_boundingRadius < m_planeHeight)
        {
            m_position.y = m_planeHeight + m_boundingRadius;
            m_velocity.y = -m_elasticity * m_velocity.y;
            m_velocity.x *= (1.0f - m_friction);
            m_velocity.z *= (1.0f - m_friction);
        }

        ClearForces();
    }

    void PhysicsComponent::AddForce(const glm::vec3& force)
    {
        m_force += force;
    }

    void PhysicsComponent::ApplyImpulse(const glm::vec3& impulse, const glm::vec3& point)
    {
        if (m_mass <= 0.0f) return;

        // Linear impulse
        m_velocity += impulse / m_mass;

        // Angular impulse
        glm::vec3 r = point - m_position;
        m_angularMomentum += glm::cross(r, impulse);
        UpdateAngularState();
    }

    void PhysicsComponent::ClearForces()
    {
        m_force = glm::vec3(0.0f);
    }

    void PhysicsComponent::IntegrateEuler(float dt)
    {
        // Linear motion
        m_acceleration = m_force / m_mass;
        m_velocity += m_acceleration * dt;
        m_position += m_velocity * dt;

        // Angular motion
        UpdateAngularState();
        if (glm::length(m_angularVelocity) > 0.0f)
        {
            float angle = glm::length(m_angularVelocity) * dt;
            glm::vec3 axis = glm::normalize(m_angularVelocity);
            m_orientation = glm::normalize(glm::angleAxis(angle, axis) * m_orientation);
        }
    }

    void PhysicsComponent::IntegrateVerlet(float dt)
    {
        if (m_previousPosition == glm::vec3(0.0f))
        {
            m_previousPosition = m_position;
        }

        glm::vec3 acceleration = m_force / m_mass;
        glm::vec3 temp = m_position;
        m_position = 2.0f * m_position - m_previousPosition + acceleration * dt * dt;
        m_previousPosition = temp;
        m_velocity = (m_position - m_previousPosition) / dt;

        // Angular motion
        UpdateAngularState();
        if (glm::length(m_angularVelocity) > 0.0f)
        {
            float angle = glm::length(m_angularVelocity) * dt;
            glm::vec3 axis = glm::normalize(m_angularVelocity);
            m_orientation = glm::normalize(glm::angleAxis(angle, axis) * m_orientation);
        }
    }

    void PhysicsComponent::IntegrateRK2(float dt) { IntegrateEuler(dt); } // Simplified
    void PhysicsComponent::IntegrateRK4(float dt) { IntegrateEuler(dt); } // Simplified

    bool PhysicsComponent::CheckCollision(const PhysicsComponent& other) const
    {
        float distance = glm::distance(m_position, other.m_position);
        return distance < (m_boundingRadius + other.m_boundingRadius);
    }

    void PhysicsComponent::ResolveCollision(PhysicsComponent& other)
    {
        if (m_type == STATIC && other.m_type == STATIC) return;

        glm::vec3 normal = glm::normalize(other.m_position - m_position);
        float distance = glm::distance(m_position, other.m_position);
        float penetration = (m_boundingRadius + other.m_boundingRadius) - distance;

        if (penetration > 0.0f)
        {
            // Separate the objects
            float totalMass = (m_type == DYNAMIC ? m_mass : 0.0f) +
                (other.m_type == DYNAMIC ? other.m_mass : 0.0f);

            if (m_type == DYNAMIC && totalMass > 0.0f)
            {
                m_position -= normal * penetration * (other.m_type == DYNAMIC ? m_mass / totalMass : 1.0f);
            }
            if (other.m_type == DYNAMIC && totalMass > 0.0f)
            {
                other.m_position += normal * penetration * (m_type == DYNAMIC ? other.m_mass / totalMass : 1.0f);
            }

            // Calculate relative velocity
            glm::vec3 relativeVelocity = other.m_velocity - m_velocity;
            float velocityAlongNormal = glm::dot(relativeVelocity, normal);

            if (velocityAlongNormal > 0) return; // Objects are separating

            // Calculate restitution
            float e = std::min(m_elasticity, other.m_elasticity);

            // Calculate impulse scalar
            float j = -(1.0f + e) * velocityAlongNormal;
            float invMass1 = m_type == DYNAMIC ? 1.0f / m_mass : 0.0f;
            float invMass2 = other.m_type == DYNAMIC ? 1.0f / other.m_mass : 0.0f;
            j /= (invMass1 + invMass2);

            // Apply impulse
            glm::vec3 impulse = j * normal;

            if (m_type == DYNAMIC)
            {
                m_velocity -= impulse * invMass1;
            }
            if (other.m_type == DYNAMIC)
            {
                other.m_velocity += impulse * invMass2;
            }
        }
    }

    void PhysicsComponent::UpdateInertiaTensor()
    {
        float inertiaFactor = 2.0f / 5.0f; // Solid sphere
        if (m_inertiaType == "hollow")
        {
            inertiaFactor = 2.0f / 3.0f;
        }

        float diagonal = inertiaFactor * m_mass * m_boundingRadius * m_boundingRadius;
        m_inertiaTensor = glm::mat3(diagonal, 0, 0,
            0, diagonal, 0,
            0, 0, diagonal);

        if (m_mass > 0.0f)
        {
            m_inertiaTensorInverse = glm::inverse(m_inertiaTensor);
        }
        else
        {
            m_inertiaTensorInverse = glm::mat3(0.0f);
        }
    }

    void PhysicsComponent::UpdateAngularState()
    {
        if (m_mass > 0.0f)
        {
            m_angularVelocity = m_inertiaTensorInverse * m_angularMomentum;
        }
    }

    void PhysicsComponent::ApplyDamping(float dt)
    {
        m_velocity *= m_damping;
        m_angularMomentum *= m_damping;

        if (glm::length(m_velocity) < 0.001f)
        {
            m_velocity = glm::vec3(0.0f);
        }
        if (glm::length(m_angularMomentum) < 0.001f)
        {
            m_angularMomentum = glm::vec3(0.0f);
            m_angularVelocity = glm::vec3(0.0f);
        }
    }
}