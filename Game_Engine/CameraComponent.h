#pragma once

#include "Component.h"
#include <glm/glm.hpp>
#include <memory>

namespace ENGINE
{
    /**
     * @brief Camera component for view/projection matrices
     */
    class CameraComponent : public Component
    {
    public:
        enum CameraType { DEVCAM, STATIC, FOLLOW };

        CameraComponent();
        CameraComponent(CameraType type, float fov = 45.0f, float nearPlane = 0.1f, float farPlane = 100.0f);

        virtual void OnUpdate(float deltaTime) override;

        // Getters
        glm::mat4 GetViewMatrix() const;
        glm::mat4 GetProjectionMatrix() const { return m_projectionMatrix; }
        glm::vec3 GetPosition() const;
        glm::vec3 GetForward() const { return m_forward; }
        glm::vec3 GetRight() const { return m_right; }
        glm::vec3 GetUp() const { return m_up; }

        // Setters
        void SetType(CameraType type) { m_type = type; }
        void SetPosition(const glm::vec3& position) { m_position = position; }
        void SetTarget(const glm::vec3& target) { m_target = target; }
        void SetFOV(float fov) { m_fov = fov; UpdateProjection(); }
        void SetAspectRatio(float aspect) { m_aspectRatio = aspect; UpdateProjection(); }
        void SetNearFar(float nearPlane, float farPlane)
        {
            m_nearPlane = nearPlane;
            m_farPlane = farPlane;
            UpdateProjection();
        }

        // Movement
        void Move(const glm::vec3& movement);
        void LookAt(const glm::vec3& target);
        void Rotate(float yaw, float pitch);

        void UpdateProjection();
        void UpdateVectors();

    private:
        CameraType m_type;
        glm::vec3 m_position;
        glm::vec3 m_target;
        glm::vec3 m_forward;
        glm::vec3 m_right;
        glm::vec3 m_up;
        glm::mat4 m_projectionMatrix;

        float m_fov;
        float m_aspectRatio;
        float m_nearPlane;
        float m_farPlane;

        float m_yaw;
        float m_pitch;
        float m_moveSpeed;
        float m_lookSensitivity;
    };
}
