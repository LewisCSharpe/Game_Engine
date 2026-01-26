#pragma once

#include "Component.h"
#include <glm/glm.hpp>
#include <glm/ext.hpp>

namespace ENGINE
{
    /**
     * @brief Transform component for position, rotation, and scale
     * Rotation is stored as Euler angles in local space:
     * - X = Pitch
     * - Y = Yaw 
     * - Z = Roll 
     * Rotations are applied in local space
     */
    class TransformComponent : public Component
    {
    public:
        TransformComponent();
        /**
         * @brief Construct transform with position
         */
        TransformComponent(const glm::vec3& position);
        /**
         * @brief Construct transform with position, rotation, and scale
         */
        TransformComponent(const glm::vec3& position, const glm::vec3& rotation, const glm::vec3& scale);

        /**
         * @brief Get local position
         */
        glm::vec3 GetPosition() const { return m_position; }
        /**
         * @brief Get local rotation
         */
        glm::vec3 GetRotation() const { return m_rotation; }
        /**
         * @brief Get local scale
         */
        glm::vec3 GetScale() const { return m_scale; }
        /**
         * @brief Get world model matrix
         */
        glm::mat4 GetModelMatrix() const;
        /**
         * @brief Get local model matrix
         */
        glm::mat4 GetLocalModelMatrix() const;
        
        /**
         * @brief Get rotation matrix only
         */
        glm::mat4 GetRotationMatrix() const;
        
        /**
         * @brief Get world position
         */
        glm::vec3 GetWorldPosition() const;
        /**
         * @brief Get world rotation
         */
        glm::vec3 GetWorldRotation() const;
        /**
         * @brief Get world scale
         */
        glm::vec3 GetWorldScale() const;
        
        /**
         * @brief Get forward direction vector
         */
        glm::vec3 GetForward() const; 
        /**
         * @brief Get right direction vector
         */
        glm::vec3 GetRight() const;   
        /**
         * @brief Get up direction vector
         */
        glm::vec3 GetUp() const;     

        /**
         * @brief Get pitch rotation in degrees
         */
        float GetPitch() const { return m_rotation.x; }
        /**
         * @brief Get yaw rotation in degrees
         */
        float GetYaw() const { return m_rotation.y; }
        /**
         * @brief Get roll rotation in degrees
         */
        float GetRoll() const { return m_rotation.z; }

        /**
         * @brief Set local position
         */
        void SetPosition(const glm::vec3& position) { m_position = position; }
        /**
         * @brief Set local rotation
         */
        void SetRotation(const glm::vec3& rotation) { m_rotation = rotation; }
        /**
         * @brief Set local scale
         */
        void SetScale(const glm::vec3& scale);
        /**
         * @brief Set uniform scale
         */
        void SetScale(float scale);
        
        /**
         * @brief Set world position
         */
        void SetWorldPosition(const glm::vec3& worldPosition);
        /**
         * @brief Set world rotation
         */
        void SetWorldRotation(const glm::vec3& worldRotation);
        /**
         * @brief Set world scale
         */
        void SetWorldScale(const glm::vec3& worldScale);

        /**
         * @brief Set pitch rotation in degrees
         */
        void SetPitch(float pitch) { m_rotation.x = pitch; }
        /**
         * @brief Set yaw rotation in degrees
         */
        void SetYaw(float yaw) { m_rotation.y = yaw; }
        /**
         * @brief Set roll rotation in degrees
         */
        void SetRoll(float roll) { m_rotation.z = roll; }

        /**
         * @brief Get X scale component
         */
        float GetScaleX() const { return m_scale.x; }
        /**
         * @brief Get Y scale component
         */
        float GetScaleY() const { return m_scale.y; }
        /**
         * @brief Get Z scale component
         */
        float GetScaleZ() const { return m_scale.z; }

        /**
         * @brief Set X scale component
         */
        void SetScaleX(float scaleX) { m_scale.x = (scaleX < 0.001f) ? 0.001f : scaleX; }
        /**
         * @brief Set Y scale component
         */
        void SetScaleY(float scaleY) { m_scale.y = (scaleY < 0.001f) ? 0.001f : scaleY; }
        /**
         * @brief Set Z scale component
         */
        void SetScaleZ(float scaleZ) { m_scale.z = (scaleZ < 0.001f) ? 0.001f : scaleZ; }

        /**
         * @brief Move position by offset
         */
        void Move(const glm::vec3& movement) { m_position += movement; }
        /**
         * @brief Rotate by offset
         */
        void Rotate(const glm::vec3& rotation) { m_rotation += rotation; }
        /**
         * @brief Scale by multiplier
         */
        void Scale(const glm::vec3& scale) { m_scale *= scale; }

        /**
         * @brief Rotate pitch by offset in degrees
         */
        void RotatePitch(float pitch) { m_rotation.x += pitch; }
        /**
         * @brief Rotate yaw by offset in degrees
         */
        void RotateYaw(float yaw) { m_rotation.y += yaw; }
        /**
         * @brief Rotate roll by offset in degrees
         */
        void RotateRoll(float roll) { m_rotation.z += roll; }

    private:
        /**
         * @brief Helper to get hierarchy parent's transform component
         */
        std::shared_ptr<TransformComponent> GetHierarchyParentTransform() const;

        glm::vec3 m_position = glm::vec3(0.0f);
        glm::vec3 m_rotation = glm::vec3(0.0f);
        glm::vec3 m_scale = glm::vec3(1.0f);
    };
}