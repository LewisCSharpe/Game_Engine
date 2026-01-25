#pragma once

#include "Core.h"
#include "BoxColliderComponent.h"
#include "RigidbodyComponent.h"
#include "TransformComponent.h"
#include "ScriptComponent.h"
#include "Script.h"
#include <glm/glm.hpp>
#include <unordered_set>
#include <unordered_map>
#include <memory>
#include <utility>

namespace ENGINE
{
    class GameObject;

    /**
     * @brief Physics system for collision detection and rigid body physics
     * Handles OBB collision detection, collision response, and physics integration
     */
    class PhysicsSystem
    {
    public:
        PhysicsSystem();
        ~PhysicsSystem() = default;

        void Initialize(CoreWeakPtr core);
        void Update(float deltaTime);

        // Gravity constant (can be adjusted)
        static constexpr float GRAVITY = -9.8f;

    private:
        // Collision detection structures
        struct CollisionInfo
        {
            bool isColliding;
            glm::vec3 normal;           // Collision normal (points from A to B)
            float penetrationDepth;     // How much objects are penetrating
        };

        struct CollisionPair
        {
            GameObjectPtr objA;
            GameObjectPtr objB;
            
            bool operator==(const CollisionPair& other) const
            {
                return (objA == other.objA && objB == other.objB) ||
                       (objA == other.objB && objB == other.objA);
            }
        };

        struct CollisionPairHash
        {
            std::size_t operator()(const CollisionPair& pair) const
            {
                // Use pointer addresses for hashing (order-independent)
                std::size_t h1 = std::hash<void*>()(pair.objA.get());
                std::size_t h2 = std::hash<void*>()(pair.objB.get());
                // Combine hashes in a way that's order-independent
                return h1 ^ (h2 << 1);
            }
        };

        // Collision detection
        CollisionInfo CheckOBBCollision(
            std::shared_ptr<BoxColliderComponent> colliderA,
            std::shared_ptr<BoxColliderComponent> colliderB) const;

        // SAT (Separating Axis Theorem) implementation
        bool TestSeparatingAxis(
            const glm::vec3& axis,
            const glm::vec3& centerA, const glm::vec3& halfExtentsA, const glm::vec3 axesA[3],
            const glm::vec3& centerB, const glm::vec3& halfExtentsB, const glm::vec3 axesB[3],
            float& overlap) const;

        // Collision response
        void ResolveCollision(
            GameObjectPtr objA, GameObjectPtr objB,
            const CollisionInfo& collisionInfo);

        // Physics integration
        void IntegrateRigidbody(std::shared_ptr<RigidbodyComponent> rigidbody, float deltaTime);

        // Collision callbacks
        void ProcessCollisionCallbacks();

        // Trigger collision callbacks
        void ProcessTriggerCallbacks();

        CoreWeakPtr m_core;
        
        // Track collision states for callbacks
        std::unordered_set<CollisionPair, CollisionPairHash> m_currentCollisions;
        std::unordered_set<CollisionPair, CollisionPairHash> m_previousCollisions;
        
        // Track trigger collision states for callbacks
        std::unordered_set<CollisionPair, CollisionPairHash> m_currentTriggers;
        std::unordered_set<CollisionPair, CollisionPairHash> m_previousTriggers;
    };
}
