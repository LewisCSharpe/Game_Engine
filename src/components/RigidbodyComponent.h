#pragma once

#include "Component.h"
#include "TransformComponent.h"
#include <glm/glm.hpp>
#include <memory>

namespace ENGINE
{
    class GameObject;
    class BoxColliderComponent;

    /**
     * @brief Rigidbody component for basic physics simulation 
     */
    class RigidbodyComponent : public Component
    {
    public:
        RigidbodyComponent();
        RigidbodyComponent(float mass, bool useGravity);
        virtual ~RigidbodyComponent() = default;

        virtual void OnStart() override;
        virtual void OnUpdate(float deltaTime) override {}

        // Getters
        float GetMass() const { return m_mass; }
        bool GetUseGravity() const { return m_useGravity; }
        glm::vec3 GetVelocity() const { return m_velocity; }
        glm::vec3 GetInitialVelocity() const { return m_initialVelocity; }
        float GetRestitution() const { return m_restitution; }
        float GetFriction() const { return m_friction; }
        
        // Setters
        void SetMass(float mass); 
        void SetUseGravity(bool useGravity) { m_useGravity = useGravity; }
        void SetVelocity(const glm::vec3& velocity) { m_velocity = velocity; }
        void SetInitialVelocity(const glm::vec3& initialVelocity) { m_initialVelocity = initialVelocity; }
        void SetRestitution(float restitution) { m_restitution = glm::clamp(restitution, 0.0f, 1.0f); }
        void SetFriction(float friction) { m_friction = glm::clamp(friction, 0.0f, 1.0f); }
        
        // Physics operations
        void AddForce(const glm::vec3& force);
        void AddImpulse(const glm::vec3& impulse);
        void ClearForces();
        
        glm::vec3 GetForce() const { return m_force; }
        
        bool HasCollider() const;
        std::shared_ptr<BoxColliderComponent> GetCollider() const;

    private:
        float m_mass;
        bool m_useGravity;
        glm::vec3 m_velocity;
        glm::vec3 m_initialVelocity;  
        glm::vec3 m_force; 
        float m_restitution;  // Bounciness : 0 = none, 1 = bouncy
        float m_friction; 
        
        std::shared_ptr<TransformComponent> GetTransform() const;
    };
}
