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
     * Can be used standalone for static colliders 
     */
    class BoxColliderComponent : public Component
    {
    public:
        BoxColliderComponent();
        BoxColliderComponent(const glm::vec3& centerOffset, const glm::vec3& halfExtents);
        virtual ~BoxColliderComponent() = default;


        glm::vec3 GetCenterOffset() const { return m_centerOffset; }
        glm::vec3 GetHalfExtents() const { return m_halfExtents; }
        bool IsTrigger() const { return m_isTrigger; }
        
        void SetCenterOffset(const glm::vec3& centerOffset) { m_centerOffset = centerOffset; }
        void SetHalfExtents(const glm::vec3& halfExtents);
        void SetIsTrigger(bool isTrigger) { m_isTrigger = isTrigger; }
        
        // OBB collision detection
        glm::vec3 GetWorldCenter() const;
        
        // world space helpers
        void GetWorldAxes(glm::vec3& axisX, glm::vec3& axisY, glm::vec3& axisZ) const;
        glm::vec3 GetWorldHalfExtents() const;
        void GetWorldCorners(glm::vec3 corners[8]) const;

    private:
        glm::vec3 m_centerOffset;
        glm::vec3 m_halfExtents;   
        bool m_isTrigger;       
        
        // helper to get transform component from parent GameObject
        std::shared_ptr<TransformComponent> GetTransform() const;
    };
}
