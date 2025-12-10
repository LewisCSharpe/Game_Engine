#pragma once

#include "Component.h"
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <memory>
#include <string>

namespace ENGINE
{
    /**
     * @brief Physics component for dynamic/static physics objects
     */
    class PhysicsComponent : public Component
    {
    public:
        enum PhysicsType { STATIC, DYNAMIC };
        enum IntegrationMethod { EULER, RK2, RK4, VERLET };

        PhysicsComponent();
        PhysicsComponent(PhysicsType type);

        virtual void OnStart() override;
        virtual void OnUpdate(float deltaTime) override;

        // Getters
        PhysicsType GetType() const { return m_type; }
        glm::vec3 GetPosition() const { return m_position; }
        glm::vec3 GetVelocity() const { return m_velocity; }
        glm::vec3 GetAcceleration() const { return m_acceleration; }
        glm::vec3 GetForce() const { return m_force; }
        float GetMass() const { return m_mass; }
        float GetBoundingRadius() const { return m_boundingRadius; }
        glm::vec3 GetAngularVelocity() const { return m_angularVelocity; }
        glm::vec3 GetAngularMomentum() const { return m_angularMomentum; }
        glm::quat GetOrientation() const { return m_orientation; }

        // Setters
        void SetType(PhysicsType type) { m_type = type; }
        void SetPosition(const glm::vec3& position) { m_position = position; }
        void SetVelocity(const glm::vec3& velocity) { m_velocity = velocity; }
        void SetAcceleration(const glm::vec3& acceleration) { m_acceleration = acceleration; }
        void SetForce(const glm::vec3& force) { m_force = force; }
        void SetMass(float mass) { m_mass = mass; }
        void SetBoundingRadius(float radius) { m_boundingRadius = radius; }
        void SetAngularVelocity(const glm::vec3& angularVelocity) { m_angularVelocity = angularVelocity; }
        void SetAngularMomentum(const glm::vec3& angularMomentum) { m_angularMomentum = angularMomentum; }
        void SetOrientation(const glm::quat& orientation) { m_orientation = orientation; }

        void SetIntegrationMethod(IntegrationMethod method) { m_integrationMethod = method; }
        void SetElasticity(float elasticity) { m_elasticity = elasticity; }
        void SetFriction(float friction) { m_friction = friction; }
        void SetDamping(float damping) { m_damping = damping; }
        void SetInertiaType(const std::string& type) { m_inertiaType = type; UpdateInertiaTensor(); }

        // Physics operations
        void AddForce(const glm::vec3& force);
        void ApplyImpulse(const glm::vec3& impulse, const glm::vec3& point);
        void ClearForces();

        // Integration methods
        void IntegrateEuler(float dt);
        void IntegrateRK2(float dt);
        void IntegrateRK4(float dt);
        void IntegrateVerlet(float dt);

        // Collision
        bool CheckCollision(const PhysicsComponent& other) const;
        void ResolveCollision(PhysicsComponent& other);

    private:
        void UpdateInertiaTensor();
        void UpdateAngularState();
        void ApplyDamping(float dt);

        PhysicsType m_type;
        glm::vec3 m_position;
        glm::vec3 m_previousPosition;
        glm::vec3 m_velocity;
        glm::vec3 m_acceleration;
        glm::vec3 m_force;

        // Angular dynamics
        glm::vec3 m_angularVelocity;
        glm::vec3 m_angularMomentum;
        glm::quat m_orientation;
        glm::mat3 m_inertiaTensor;
        glm::mat3 m_inertiaTensorInverse;

        // Physics properties
        float m_mass;
        float m_boundingRadius;
        float m_elasticity;
        float m_friction;
        float m_damping;
        std::string m_inertiaType;
        IntegrationMethod m_integrationMethod;

        // Ground plane collision
        float m_planeHeight;
    };
}
