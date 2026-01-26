#pragma once

#include "Component.h"
#include "TransformComponent.h"
#include <glm/glm.hpp>
#include <memory>

namespace ENGINE
{
    /**
     * @brief Camera component for view / projection matrices
     */
    class CameraComponent : public Component
    {
    public:
        enum CameraType { DEVCAM, STATIC, FOLLOW };
        enum ControlMode { ROTATION, LOOK_AT };  // camera control mode, ROTATION = object transfom, LOOK_AT fixed position allways lookat

        CameraComponent();
        /**
         * @brief Construct camera with type and projection parameters
         */
        CameraComponent(CameraType type, float fov = 45.0f, float nearPlane = 0.1f, float farPlane = 100.0f);

        /**
         * @brief Initialise camera component
         */
        virtual void OnStart() override;
        /**
         * @brief Update camera component
         */
        virtual void OnUpdate(float deltaTime) override;

        /**
         * @brief Get view matrix
         */
        glm::mat4 GetViewMatrix() const;
        /**
         * @brief Get projection matrix
         */
        glm::mat4 GetProjectionMatrix() const { return m_projectionMatrix; }
        /**
         * @brief Get camera position
         */
        glm::vec3 GetPosition() const;
        /**
         * @brief Get forward direction vector
         */
        glm::vec3 GetForward() const { return m_forward; }
        /**
         * @brief Get right direction vector
         */
        glm::vec3 GetRight() const { return m_right; }
        /**
         * @brief Get up direction vector
         */
        glm::vec3 GetUp() const { return m_up; }
        /**
         * @brief Get look at target position
         */
        glm::vec3 GetLookAt() const { return m_lookAt; }
        /**
         * @brief Get field of view
         */
        float GetFOV() const { return m_fov; }
        /**
         * @brief Get near plane distance
         */
        float GetNearPlane() const { return m_nearPlane; }
        /**
         * @brief Get far plane distance
         */
        float GetFarPlane() const { return m_farPlane; }

        /**
         * @brief Set camera type
         */
        void SetType(CameraType type) { m_type = type; }
        /**
         * @brief Set control mode
         */
        void SetControlMode(ControlMode mode) { m_controlMode = mode; UpdateVectors(); }
        /**
         * @brief Get control mode
         */
        ControlMode GetControlMode() const { return m_controlMode; }
        
        /**
         * @brief Set look at target position
         */
        void SetLookAt(const glm::vec3& lookAt);
        /**
         * @brief Set up vector
         */
        void SetUpVector(const glm::vec3& up) { m_upVector = up; UpdateVectors(); }
        /**
         * @brief Set field of view
         */
        void SetFOV(float fov) { m_fov = fov; UpdateProjection(); }
        /**
         * @brief Set aspect ratio
         */
        void SetAspectRatio(float aspect) { m_aspectRatio = aspect; UpdateProjection(); }
        /**
         * @brief Set near and far plane distances
         */
        void SetNearFar(float nearPlane, float farPlane)
        {
            m_nearPlane = nearPlane;
            m_farPlane = farPlane;
            UpdateProjection();
        }

        /**
         * @brief Move camera position
         */
        void Move(const glm::vec3& movement);
        /**
         * @brief Look at target position
         */
        void LookAt(const glm::vec3& target) { SetLookAt(target); }
        /**
         * @brief Rotate camera by yaw and pitch
         */
        void Rotate(float yaw, float pitch);

        /**
         * @brief Update projection matrix
         */
        void UpdateProjection();
        /**
         * @brief Update camera direction vectors
         */
        void UpdateVectors();

    private:
        CameraType m_type;
        ControlMode m_controlMode;  
        glm::vec3 m_lookAt;
        glm::vec3 m_upVector;      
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
