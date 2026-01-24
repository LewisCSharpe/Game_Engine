#pragma once

#include "Component.h"
#include <glm/glm.hpp>
#include <glm/ext.hpp>

namespace ENGINE
{
    /**
     * @brief Transform component for position, rotation, and scale
     * 
     * Rotation is stored as Euler angles in local space:
     * - X = Pitch
     * - Y = Yaw 
     * - Z = Roll 
     * 
     * Rotations are applied in local space allowing more editor friendly rotational behavior.
     */
    class TransformComponent : public Component
    {
    public:
        TransformComponent();
        TransformComponent(const glm::vec3& position);
        TransformComponent(const glm::vec3& position, const glm::vec3& rotation, const glm::vec3& scale);

        // Getters
        glm::vec3 GetPosition() const { return m_position; }
        glm::vec3 GetRotation() const { return m_rotation; }
        glm::vec3 GetScale() const { return m_scale; }
        glm::mat4 GetModelMatrix() const;
        glm::mat4 GetLocalModelMatrix() const;  // Local transform matrix
        
        // Get rotation only, no posiiton or scale
        glm::mat4 GetRotationMatrix() const;
        
        // World space getters 
        glm::vec3 GetWorldPosition() const;
        glm::vec3 GetWorldRotation() const;
        glm::vec3 GetWorldScale() const;
        
        // get direction vectors from rotation 
        glm::vec3 GetForward() const; 
        glm::vec3 GetRight() const;   
        glm::vec3 GetUp() const;     

        // rotation getters (Euler angles in degrees)
        float GetPitch() const { return m_rotation.x; }  // x
        float GetYaw() const { return m_rotation.y; }   // y
        float GetRoll() const { return m_rotation.z; }  // z

        // Setters
        void SetPosition(const glm::vec3& position) { m_position = position; }
        void SetRotation(const glm::vec3& rotation) { m_rotation = rotation; }
        void SetScale(const glm::vec3& scale);
        void SetScale(float scale);
        
        // World space setters (for compatibility, sets local values when no parent)
        void SetWorldPosition(const glm::vec3& worldPosition);
        void SetWorldRotation(const glm::vec3& worldRotation);
        void SetWorldScale(const glm::vec3& worldScale);

        // Rotation setters (Euler angles in degrees)
        void SetPitch(float pitch) { m_rotation.x = pitch; }
        void SetYaw(float yaw) { m_rotation.y = yaw; }
        void SetRoll(float roll) { m_rotation.z = roll; }

        // Scale component getters
        float GetScaleX() const { return m_scale.x; }
        float GetScaleY() const { return m_scale.y; }
        float GetScaleZ() const { return m_scale.z; }

        // Scale component setters (with validation - clamps to prevent zero/negative)
        void SetScaleX(float scaleX) { m_scale.x = (scaleX < 0.001f) ? 0.001f : scaleX; }
        void SetScaleY(float scaleY) { m_scale.y = (scaleY < 0.001f) ? 0.001f : scaleY; }
        void SetScaleZ(float scaleZ) { m_scale.z = (scaleZ < 0.001f) ? 0.001f : scaleZ; }

        // Transform operations
        void Move(const glm::vec3& movement) { m_position += movement; }
        void Rotate(const glm::vec3& rotation) { m_rotation += rotation; }
        void Scale(const glm::vec3& scale) { m_scale *= scale; }

        // Local space rotation operations (in degrees)
        void RotatePitch(float pitch) { m_rotation.x += pitch; }
        void RotateYaw(float yaw) { m_rotation.y += yaw; }
        void RotateRoll(float roll) { m_rotation.z += roll; }

    private:
        // Helper to get hierarchy parent's transform component
        std::shared_ptr<TransformComponent> GetHierarchyParentTransform() const;

        glm::vec3 m_position = glm::vec3(0.0f);
        glm::vec3 m_rotation = glm::vec3(0.0f);
        glm::vec3 m_scale = glm::vec3(1.0f);
    };
}