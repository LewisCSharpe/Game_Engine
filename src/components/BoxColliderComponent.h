#pragma once

#include "Component.h"
#include "TransformComponent.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <memory>

namespace ENGINE
{
    class GameObject;

    /**
     * @brief Box collider component for OBB (Oriented Bounding Box) collision detection
     * Can be used standalone for static colliders or with RigidbodyComponent for dynamic objects
     */
    class BoxColliderComponent : public Component
    {
    public:
        BoxColliderComponent();
        BoxColliderComponent(const glm::vec3& centerOffset, const glm::vec3& halfExtents);
        virtual ~BoxColliderComponent() = default;

        // Getters
        glm::vec3 GetCenterOffset() const { return m_centerOffset; }
        glm::vec3 GetHalfExtents() const { return m_halfExtents; }
        bool IsTrigger() const { return m_isTrigger; }
        
        // Setters
        void SetCenterOffset(const glm::vec3& centerOffset) { m_centerOffset = centerOffset; }
        void SetHalfExtents(const glm::vec3& halfExtents);
        void SetIsTrigger(bool isTrigger) { m_isTrigger = isTrigger; }
        
        // OBB collision detection helpers
        // Get world-space center of the OBB
        glm::vec3 GetWorldCenter() const;
        
        // Get world-space axes of the OBB (normalized)
        void GetWorldAxes(glm::vec3& axisX, glm::vec3& axisY, glm::vec3& axisZ) const;
        
        // Get world-space half-extents (scaled by transform)
        glm::vec3 GetWorldHalfExtents() const;
        
        // Get all 8 corners of the OBB in world space
        void GetWorldCorners(glm::vec3 corners[8]) const;

    private:
        glm::vec3 m_centerOffset;  // Local space offset from transform center
        glm::vec3 m_halfExtents;   // Half-extents in local space (will be scaled by transform)
        bool m_isTrigger;           // If true, this collider is a trigger (no physical collision response)
        
        // Helper to get transform component from parent GameObject
        std::shared_ptr<TransformComponent> GetTransform() const;
    };
}
