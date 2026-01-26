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

        /**
         * @brief Initialize physics system
         */
        void Initialize(CoreWeakPtr core);
        /**
         * @brief Update physics system
         */
        void Update(float deltaTime);

        /**
         * @brief Gravity constant
         */
        static constexpr float GRAVITY = -9.8f;

    private:
        /**
         * @brief Collision information structure
         */
        struct CollisionInfo
        {
            bool isColliding;
            glm::vec3 normal;
            float penetrationDepth;
        };

        /**
         * @brief Collision pair structure
         */
        struct CollisionPair
        {
            GameObjectPtr objA;
            GameObjectPtr objB;
            
            /**
             * @brief Equality operator for collision pairs
             */
            bool operator==(const CollisionPair& other) const
            {
                return (objA == other.objA && objB == other.objB) || (objA == other.objB && objB == other.objA);
            }
        };

        /**
         * @brief Hash function for collision pairs
         */
        struct CollisionPairHash
        {
            /**
             * @brief Hash operator for collision pairs
             */
            std::size_t operator()(const CollisionPair& pair) const
            {
                std::size_t h1 = std::hash<void*>()(pair.objA.get());
                std::size_t h2 = std::hash<void*>()(pair.objB.get());
                return h1 ^ (h2 << 1);
            }
        };

        /**
         * @brief Check OBB collision between two colliders
         */
        CollisionInfo CheckOBBCollision(std::shared_ptr<BoxColliderComponent> colliderA, std::shared_ptr<BoxColliderComponent> colliderB) const;

        /**
         * @brief Test separating axis for SAT collision detection
         */
        bool TestSeparatingAxis( const glm::vec3& axis,
            const glm::vec3& centerA, const glm::vec3& halfExtentsA, const glm::vec3 axesA[3],
            const glm::vec3& centerB, const glm::vec3& halfExtentsB, const glm::vec3 axesB[3],
            float& overlap) const;

        /**
         * @brief Resolve collision between two GameObjects
         */
        void ResolveCollision(GameObjectPtr objA, GameObjectPtr objB, const CollisionInfo& collisionInfo);

        /**
         * @brief Integrate rigidbody physics
         */
        void IntegrateRigidbody(std::shared_ptr<RigidbodyComponent> rigidbody, float deltaTime);

        /**
         * @brief Process collision callbacks
         */
        void ProcessCollisionCallbacks();

        /**
         * @brief Process trigger callbacks
         */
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
