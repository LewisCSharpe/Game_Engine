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
     * @brief Box collider component for OBB (Oriernted Bounding Box) collision detection
     * Can be used standalone for static non rigidbody colliders 
     */
    class BoxColliderComponent : public Component
    {
    public:
        BoxColliderComponent();
        /**
         * @brief Construct box collider with center offset and half extents
         */
        BoxColliderComponent(const glm::vec3& centerOffset, const glm::vec3& halfExtents);
        virtual ~BoxColliderComponent() = default;

        /**
         * @brief Get center offset from transform
         */
        glm::vec3 GetCenterOffset() const { return m_centerOffset; }
        /**
         * @brief Get half extents
         */
        glm::vec3 GetHalfExtents() const { return m_halfExtents; }
        /**
         * @brief Check if collider is a trigger
         */
        bool IsTrigger() const { return m_isTrigger; }
        
        /**
         * @brief Set center offset from transform
         */
        void SetCenterOffset(const glm::vec3& centerOffset) { m_centerOffset = centerOffset; }
        /**
         * @brief Set half extents
         */
        void SetHalfExtents(const glm::vec3& halfExtents);
        /**
         * @brief Set trigger state
         */
        void SetIsTrigger(bool isTrigger) { m_isTrigger = isTrigger; }
        
        /**
         * @brief Get world space center position
         */
        glm::vec3 GetWorldCenter() const;
        
        /**
         * @brief Get world space axes
         */
        void GetWorldAxes(glm::vec3& axisX, glm::vec3& axisY, glm::vec3& axisZ) const;
        /**
         * @brief Get world space half extents
         */
        glm::vec3 GetWorldHalfExtents() const;
        /**
         * @brief Get world space corner positions
         */
        void GetWorldCorners(glm::vec3 corners[8]) const;

    private:
        glm::vec3 m_centerOffset;
        glm::vec3 m_halfExtents;   
        bool m_isTrigger;       
        
        // helper to get transform component from parent GameObject
        std::shared_ptr<TransformComponent> GetTransform() const;
    };
}
