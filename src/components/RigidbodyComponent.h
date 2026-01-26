#pragma once

#include "Component.h"
#include "TransformComponent.h"
#include <glm/glm.hpp>
#include <memory>

namespace ENGINE
{
    // Forward Declarations
    class GameObject;
    class BoxColliderComponent;

    /**
     * @brief Rigidbody component for basic physics simulation 
     */
    class RigidbodyComponent : public Component
    {
    public:
        RigidbodyComponent();
        /**
         * @brief Construct rigidbody with mass and gravity settings
         */
        RigidbodyComponent(float mass, bool useGravity);
        virtual ~RigidbodyComponent() = default;

        /**
         * @brief Initialize rigidbody component
         */
        virtual void OnStart() override;
        /**
         * @brief Update rigidbody component
         */
        virtual void OnUpdate(float deltaTime) override {}

        /**
         * @brief Get mass
         */
        float GetMass() const { return m_mass; }
        /**
         * @brief Get gravity usage flag
         */
        bool GetUseGravity() const { return m_useGravity; }
        /**
         * @brief Get current velocity
         */
        glm::vec3 GetVelocity() const { return m_velocity; }
        /**
         * @brief Get initial velocity
         */
        glm::vec3 GetInitialVelocity() const { return m_initialVelocity; }
        /**
         * @brief Get restitution coefficient
         */
        float GetRestitution() const { return m_restitution; }
        /**
         * @brief Get frictio coefficient
         */
        float GetFriction() const { return m_friction; }
        
        /**
         * @brief Set mass
         */
        void SetMass(float mass); 
        /**
         * @brief Set gravity usage flag
         */
        void SetUseGravity(bool useGravity) { m_useGravity = useGravity; }
        /**
         * @brief Set current velocity
         */
        void SetVelocity(const glm::vec3& velocity) { m_velocity = velocity; }
        /**
         * @brief Set initial velocity
         */
        void SetInitialVelocity(const glm::vec3& initialVelocity) { m_initialVelocity = initialVelocity; }
        /**
         * @brief Set restitution coefficient
         */
        void SetRestitution(float restitution) { m_restitution = glm::clamp(restitution, 0.0f, 1.0f); }
        /**
         * @brief Set friction coefficient
         */
        void SetFriction(float friction) { m_friction = glm::clamp(friction, 0.0f, 1.0f); }
        
        /**
         * @brief Add force to rigidbody
         */
        void AddForce(const glm::vec3& force);
        /**
         * @brief Add impulse to rigidbody
         */
        void AddImpulse(const glm::vec3& impulse);
        /**
         * @brief Clear all accumulated forces
         */
        void ClearForces();
        
        /**
         * @brief Get accumulated force
         */
        glm::vec3 GetForce() const { return m_force; }
        
        /**
         * @brief Check if rigidbody has a collider
         */
        bool HasCollider() const;
        /**
         * @brief Get associated box collider component
         */
        std::shared_ptr<BoxColliderComponent> GetCollider() const;

    private:
        float m_mass;
        bool m_useGravity;
        glm::vec3 m_velocity;
        glm::vec3 m_initialVelocity;  
        glm::vec3 m_force; 
        float m_restitution;  // bounciness : 0 = none, 1 = bouncy
        float m_friction; 
        
        std::shared_ptr<TransformComponent> GetTransform() const;
    };
}
