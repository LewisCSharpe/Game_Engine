#include "PhysicsSystem.h"
#include "Core.h"
#include "GameObject.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>

namespace ENGINE
{
    PhysicsSystem::PhysicsSystem()
    {
    }

    void PhysicsSystem::Initialize(CoreWeakPtr core)
    {
        m_core = core;
    }

    void PhysicsSystem::Update(float deltaTime)
    {
        auto core = m_core.lock();
        if (!core)
        {
            return;
        }

        // Get all GameObjects
        const auto& gameObjects = core->GetGameObjects();

        // Clear current collisions and triggers (will be repopulated)
        m_previousCollisions = m_currentCollisions;
        m_currentCollisions.clear();
        m_previousTriggers = m_currentTriggers;
        m_currentTriggers.clear();

        // Collect all objects with colliders and/or rigidbodies
        std::vector<GameObjectPtr> physicsObjects;
        for (const auto& gameObject : gameObjects)
        {
            if (!gameObject || !gameObject->IsAlive())
            {
                continue;
            }

            auto collider = gameObject->GetComponent<BoxColliderComponent>();
            auto rigidbody = gameObject->GetComponent<RigidbodyComponent>();

            if (collider || rigidbody)
            {
                physicsObjects.push_back(gameObject);
            }
        }

        // Apply gravity to rigidbodies
        for (auto& gameObject : physicsObjects)
        {
            auto rigidbody = gameObject->GetComponent<RigidbodyComponent>();
            if (rigidbody && rigidbody->GetUseGravity())
            {
                float mass = rigidbody->GetMass();
                glm::vec3 gravityForce(0.0f, GRAVITY * mass, 0.0f);
                rigidbody->AddForce(gravityForce);
            }
        }

        // Integrate physics for all rigidbodies
        for (auto& gameObject : physicsObjects)
        {
            auto rigidbody = gameObject->GetComponent<RigidbodyComponent>();
            if (rigidbody)
            {
                IntegrateRigidbody(rigidbody, deltaTime);
            }
        }

        // Check collisions between all pairs
        for (size_t i = 0; i < physicsObjects.size(); ++i)
        {
            for (size_t j = i + 1; j < physicsObjects.size(); ++j)
            {
                auto objA = physicsObjects[i];
                auto objB = physicsObjects[j];

                auto colliderA = objA->GetComponent<BoxColliderComponent>();
                auto colliderB = objB->GetComponent<BoxColliderComponent>();

                if (!colliderA || !colliderB)
                {
                    continue;
                }

                // Check collision
                CollisionInfo collisionInfo = CheckOBBCollision(colliderA, colliderB);

                if (collisionInfo.isColliding)
                {
                    bool isTriggerA = colliderA->IsTrigger();
                    bool isTriggerB = colliderB->IsTrigger();
                    
                    // Record collision pair
                    CollisionPair pair;
                    pair.objA = objA;
                    pair.objB = objB;
                    
                    // If either collider is a trigger, treat as trigger collision
                    if (isTriggerA || isTriggerB)
                    {
                        m_currentTriggers.insert(pair);
                    }
                    else
                    {
                        // Both are regular colliders - physical collision
                        m_currentCollisions.insert(pair);
                        
                        // Resolve collision (only for non-trigger colliders)
                        ResolveCollision(objA, objB, collisionInfo);
                    }
                }
            }
        }

        // Process collision callbacks
        ProcessCollisionCallbacks();
        
        // Process trigger callbacks
        ProcessTriggerCallbacks();
    }

    PhysicsSystem::CollisionInfo PhysicsSystem::CheckOBBCollision(
        std::shared_ptr<BoxColliderComponent> colliderA,
        std::shared_ptr<BoxColliderComponent> colliderB) const
    {
        CollisionInfo info;
        info.isColliding = false;
        info.normal = glm::vec3(0.0f);
        info.penetrationDepth = 0.0f;

        // Get world-space properties
        glm::vec3 centerA = colliderA->GetWorldCenter();
        glm::vec3 centerB = colliderB->GetWorldCenter();
        glm::vec3 halfExtentsA = colliderA->GetWorldHalfExtents();
        glm::vec3 halfExtentsB = colliderB->GetWorldHalfExtents();

        glm::vec3 axesA[3], axesB[3];
        colliderA->GetWorldAxes(axesA[0], axesA[1], axesA[2]);
        colliderB->GetWorldAxes(axesB[0], axesB[1], axesB[2]);

        // Test 15 separating axes (3 from A, 3 from B, 9 cross products)
        float minOverlap = std::numeric_limits<float>::max();
        glm::vec3 collisionNormal(0.0f);

        // Test axes from box A
        for (int i = 0; i < 3; ++i)
        {
            float overlap;
            if (!TestSeparatingAxis(axesA[i], centerA, halfExtentsA, axesA,
                                    centerB, halfExtentsB, axesB, overlap))
            {
                return info; // Separating axis found, no collision
            }
            if (overlap < minOverlap)
            {
                minOverlap = overlap;
                collisionNormal = axesA[i];
            }
        }

        // Test axes from box B
        for (int i = 0; i < 3; ++i)
        {
            float overlap;
            if (!TestSeparatingAxis(axesB[i], centerA, halfExtentsA, axesA,
                                    centerB, halfExtentsB, axesB, overlap))
            {
                return info; // Separating axis found, no collision
            }
            if (overlap < minOverlap)
            {
                minOverlap = overlap;
                collisionNormal = axesB[i];
            }
        }

        // Test cross products of axes (9 combinations)
        for (int i = 0; i < 3; ++i)
        {
            for (int j = 0; j < 3; ++j)
            {
                glm::vec3 axis = glm::cross(axesA[i], axesB[j]);
                float length = glm::length(axis);
                
                // Skip if axes are parallel (cross product is zero)
                if (length < 0.0001f)
                {
                    continue;
                }

                axis = glm::normalize(axis);
                float overlap;
                if (!TestSeparatingAxis(axis, centerA, halfExtentsA, axesA,
                                        centerB, halfExtentsB, axesB, overlap))
                {
                    return info; // Separating axis found, no collision
                }
                if (overlap < minOverlap)
                {
                    minOverlap = overlap;
                    collisionNormal = axis;
                }
            }
        }

        // All axes tested, collision confirmed
        info.isColliding = true;
        info.penetrationDepth = minOverlap;

        // Determine collision normal direction (from A to B)
        glm::vec3 centerDiff = centerB - centerA;
        if (glm::dot(centerDiff, collisionNormal) < 0.0f)
        {
            collisionNormal = -collisionNormal;
        }
        info.normal = collisionNormal;

        return info;
    }

    bool PhysicsSystem::TestSeparatingAxis(
        const glm::vec3& axis,
        const glm::vec3& centerA, const glm::vec3& halfExtentsA, const glm::vec3 axesA[3],
        const glm::vec3& centerB, const glm::vec3& halfExtentsB, const glm::vec3 axesB[3],
        float& overlap) const
    {
        // Project centers onto axis
        float centerAProj = glm::dot(centerA, axis);
        float centerBProj = glm::dot(centerB, axis);

        // Calculate projection radius for box A
        float radiusA = 0.0f;
        for (int i = 0; i < 3; ++i)
        {
            radiusA += halfExtentsA[i] * std::abs(glm::dot(axesA[i], axis));
        }

        // Calculate projection radius for box B
        float radiusB = 0.0f;
        for (int i = 0; i < 3; ++i)
        {
            radiusB += halfExtentsB[i] * std::abs(glm::dot(axesB[i], axis));
        }

        // Check if projections overlap
        float distance = std::abs(centerAProj - centerBProj);
        float totalRadius = radiusA + radiusB;

        if (distance >= totalRadius)
        {
            return false; // Separating axis found
        }

        // Calculate overlap
        overlap = totalRadius - distance;
        return true; // Overlap found
    }

    void PhysicsSystem::ResolveCollision(
        GameObjectPtr objA, GameObjectPtr objB,
        const CollisionInfo& collisionInfo)
    {
        auto rigidbodyA = objA->GetComponent<RigidbodyComponent>();
        auto rigidbodyB = objB->GetComponent<RigidbodyComponent>();

        // If both are static (no rigidbodies), no response needed
        if (!rigidbodyA && !rigidbodyB)
        {
            return;
        }

        auto transformA = objA->GetComponent<TransformComponent>();
        auto transformB = objB->GetComponent<TransformComponent>();

        if (!transformA || !transformB)
        {
            return;
        }

        // Separate objects to resolve penetration
        float totalMass = 0.0f;
        if (rigidbodyA) totalMass += rigidbodyA->GetMass();
        if (rigidbodyB) totalMass += rigidbodyB->GetMass();

        if (totalMass > 0.0f)
        {
            float separationA = 0.0f;
            float separationB = 0.0f;

            if (rigidbodyA && rigidbodyB)
            {
                // Both dynamic - separate based on mass ratio
                float massA = rigidbodyA->GetMass();
                float massB = rigidbodyB->GetMass();
                separationA = -collisionInfo.penetrationDepth * (massB / totalMass);
                separationB = collisionInfo.penetrationDepth * (massA / totalMass);
            }
            else if (rigidbodyA)
            {
                // Only A is dynamic
                separationA = -collisionInfo.penetrationDepth;
            }
            else if (rigidbodyB)
            {
                // Only B is dynamic
                separationB = collisionInfo.penetrationDepth;
            }

            // Apply separation
            if (rigidbodyA)
            {
                glm::vec3 posA = transformA->GetPosition();
                transformA->SetPosition(posA + collisionInfo.normal * separationA);
            }
            if (rigidbodyB)
            {
                glm::vec3 posB = transformB->GetPosition();
                transformB->SetPosition(posB + collisionInfo.normal * separationB);
            }
        }

        // Apply collision response (impulse)
        if (rigidbodyA || rigidbodyB)
        {
            glm::vec3 velocityA = rigidbodyA ? rigidbodyA->GetVelocity() : glm::vec3(0.0f);
            glm::vec3 velocityB = rigidbodyB ? rigidbodyB->GetVelocity() : glm::vec3(0.0f);

            glm::vec3 relativeVelocity = velocityB - velocityA;
            float velocityAlongNormal = glm::dot(relativeVelocity, collisionInfo.normal);

            // Don't resolve if velocities are separating
            if (velocityAlongNormal > 0.0f)
            {
                return;
            }

            // Calculate restitution (bounciness)
            float restitution = 0.3f;
            if (rigidbodyA && rigidbodyB)
            {
                restitution = (rigidbodyA->GetRestitution() + rigidbodyB->GetRestitution()) * 0.5f;
            }
            else if (rigidbodyA)
            {
                restitution = rigidbodyA->GetRestitution();
            }
            else if (rigidbodyB)
            {
                restitution = rigidbodyB->GetRestitution();
            }

            // Calculate impulse scalar
            float invMassA = rigidbodyA ? 1.0f / rigidbodyA->GetMass() : 0.0f;
            float invMassB = rigidbodyB ? 1.0f / rigidbodyB->GetMass() : 0.0f;

            float j = -(1.0f + restitution) * velocityAlongNormal;
            j /= (invMassA + invMassB);

            // Apply impulse
            glm::vec3 impulse = j * collisionInfo.normal;

            if (rigidbodyA)
            {
                rigidbodyA->AddImpulse(-impulse);
            }
            if (rigidbodyB)
            {
                rigidbodyB->AddImpulse(impulse);
            }

            // Apply friction (simplified)
            if (rigidbodyA || rigidbodyB)
            {
                float friction = 0.2f;
                if (rigidbodyA && rigidbodyB)
                {
                    friction = (rigidbodyA->GetFriction() + rigidbodyB->GetFriction()) * 0.5f;
                }
                else if (rigidbodyA)
                {
                    friction = rigidbodyA->GetFriction();
                }
                else if (rigidbodyB)
                {
                    friction = rigidbodyB->GetFriction();
                }

                // Calculate tangent velocity
                glm::vec3 tangent = relativeVelocity - collisionInfo.normal * velocityAlongNormal;
                float tangentLength = glm::length(tangent);
                if (tangentLength > 0.0001f)
                {
                    tangent = glm::normalize(tangent);
                    glm::vec3 frictionImpulse = -tangent * friction * j;

                    if (rigidbodyA)
                    {
                        rigidbodyA->AddImpulse(-frictionImpulse);
                    }
                    if (rigidbodyB)
                    {
                        rigidbodyB->AddImpulse(frictionImpulse);
                    }
                }
            }
        }
    }

    void PhysicsSystem::IntegrateRigidbody(std::shared_ptr<RigidbodyComponent> rigidbody, float deltaTime)
    {
        // Skip if deltaTime is invalid (allow very small positive values for first frame)
        if (deltaTime <= 0.0f || deltaTime > 1.0f)
        {
            return;
        }

        auto parent = rigidbody->GetParent().lock();
        if (!parent)
        {
            return;
        }

        auto gameObject = std::dynamic_pointer_cast<GameObject>(parent);
        if (!gameObject)
        {
            return;
        }

        auto transform = gameObject->GetComponent<TransformComponent>();
        if (!transform)
        {
            return;
        }

        // Euler integration
        float mass = rigidbody->GetMass();
        if (mass <= 0.0f)
        {
            return;
        }

        // Calculate acceleration from force
        glm::vec3 force = rigidbody->GetForce();
        glm::vec3 acceleration = force / mass;

        // Update velocity
        glm::vec3 velocity = rigidbody->GetVelocity();
        velocity += acceleration * deltaTime;
        rigidbody->SetVelocity(velocity);

        // Update position
        glm::vec3 position = transform->GetPosition();
        position += velocity * deltaTime;
        transform->SetPosition(position);

        // Clear forces
        rigidbody->ClearForces();
    }

    void PhysicsSystem::ProcessCollisionCallbacks()
    {
        // Find new collisions (OnCollisionEnter)
        for (const auto& pair : m_currentCollisions)
        {
            if (m_previousCollisions.find(pair) == m_previousCollisions.end())
            {
                // New collision - call OnCollisionEnter
                auto scriptA = pair.objA->GetComponent<ScriptComponent>();
                auto scriptB = pair.objB->GetComponent<ScriptComponent>();

                if (scriptA && scriptA->GetScriptInstance())
                {
                    scriptA->GetScriptInstance()->OnCollisionEnter(pair.objB);
                }
                if (scriptB && scriptB->GetScriptInstance())
                {
                    scriptB->GetScriptInstance()->OnCollisionEnter(pair.objA);
                }
            }
        }

        // Find ended collisions (OnCollisionExit)
        for (const auto& pair : m_previousCollisions)
        {
            if (m_currentCollisions.find(pair) == m_currentCollisions.end())
            {
                // Collision ended - call OnCollisionExit
                auto scriptA = pair.objA->GetComponent<ScriptComponent>();
                auto scriptB = pair.objB->GetComponent<ScriptComponent>();

                if (scriptA && scriptA->GetScriptInstance())
                {
                    scriptA->GetScriptInstance()->OnCollisionExit(pair.objB);
                }
                if (scriptB && scriptB->GetScriptInstance())
                {
                    scriptB->GetScriptInstance()->OnCollisionExit(pair.objA);
                }
            }
        }
    }

    void PhysicsSystem::ProcessTriggerCallbacks()
    {
        // Find new trigger collisions (OnTriggerEnter)
        for (const auto& pair : m_currentTriggers)
        {
            if (m_previousTriggers.find(pair) == m_previousTriggers.end())
            {
                // New trigger collision - call OnTriggerEnter
                auto scriptA = pair.objA->GetComponent<ScriptComponent>();
                auto scriptB = pair.objB->GetComponent<ScriptComponent>();

                if (scriptA && scriptA->GetScriptInstance())
                {
                    scriptA->GetScriptInstance()->OnTriggerEnter(pair.objB);
                }
                if (scriptB && scriptB->GetScriptInstance())
                {
                    scriptB->GetScriptInstance()->OnTriggerEnter(pair.objA);
                }
            }
        }

        // Find ended trigger collisions (OnTriggerExit)
        for (const auto& pair : m_previousTriggers)
        {
            if (m_currentTriggers.find(pair) == m_currentTriggers.end())
            {
                // Trigger collision ended - call OnTriggerExit
                auto scriptA = pair.objA->GetComponent<ScriptComponent>();
                auto scriptB = pair.objB->GetComponent<ScriptComponent>();

                if (scriptA && scriptA->GetScriptInstance())
                {
                    scriptA->GetScriptInstance()->OnTriggerExit(pair.objB);
                }
                if (scriptB && scriptB->GetScriptInstance())
                {
                    scriptB->GetScriptInstance()->OnTriggerExit(pair.objA);
                }
            }
        }
    }
}
