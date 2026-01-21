#pragma once

#include "Component.h"
#include "TransformComponent.h"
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
        enum ControlMode { ROTATION, LOOK_AT };  // How camera orientation is controlled

        CameraComponent();
        CameraComponent(CameraType type, float fov = 45.0f, float nearPlane = 0.1f, float farPlane = 100.0f);

        virtual void OnStart() override;
        virtual void OnUpdate(float deltaTime) override;

        // Getters
        glm::mat4 GetViewMatrix() const;
        glm::mat4 GetProjectionMatrix() const { return m_projectionMatrix; }
        glm::vec3 GetPosition() const;
        glm::vec3 GetForward() const { return m_forward; }
        glm::vec3 GetRight() const { return m_right; }
        glm::vec3 GetUp() const { return m_up; }
        glm::vec3 GetLookAt() const { return m_lookAt; }
        float GetFOV() const { return m_fov; }
        float GetNearPlane() const { return m_nearPlane; }
        float GetFarPlane() const { return m_farPlane; }

        // Setters
        void SetType(CameraType type) { m_type = type; }
        void SetControlMode(ControlMode mode) { m_controlMode = mode; UpdateVectors(); }
        ControlMode GetControlMode() const { return m_controlMode; }
        
        void SetLookAt(const glm::vec3& lookAt);
        void SetUpVector(const glm::vec3& up) { m_upVector = up; UpdateVectors(); }
        void SetFOV(float fov) { m_fov = fov; UpdateProjection(); }
        void SetAspectRatio(float aspect) { m_aspectRatio = aspect; UpdateProjection(); }
        void SetNearFar(float nearPlane, float farPlane)
        {
            m_nearPlane = nearPlane;
            m_farPlane = farPlane;
            UpdateProjection();
        }

        // Movement (modifies TransformComponent)
        void Move(const glm::vec3& movement);
        void LookAt(const glm::vec3& target) { SetLookAt(target); }
        void Rotate(float yaw, float pitch);

        void UpdateProjection();
        void UpdateVectors();  // Public so it can be called when TransformComponent position changes

    private:
        CameraType m_type;
        ControlMode m_controlMode;  // How camera orientation is controlled (ROTATION or LOOK_AT)
        glm::vec3 m_lookAt;         // Target position to look at (used in LOOK_AT mode)
        glm::vec3 m_upVector;       // Up vector (default: 0,1,0)
        glm::vec3 m_forward;        // Calculated forward vector
        glm::vec3 m_right;          // Calculated right vector
        glm::vec3 m_up;             // Calculated up vector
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
