#include "CameraComponent.h"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>

namespace ENGINE
{
    CameraComponent::CameraComponent()
        : m_type(STATIC),
        m_position(0.0f, 0.0f, 10.0f),
        m_target(0.0f, 0.0f, 0.0f),
        m_fov(45.0f),
        m_aspectRatio(16.0f / 9.0f),
        m_nearPlane(0.1f),
        m_farPlane(100.0f),
        m_yaw(-90.0f),
        m_pitch(0.0f),
        m_moveSpeed(5.0f),
        m_lookSensitivity(0.1f)
    {
        UpdateVectors();
        UpdateProjection();
    }

    CameraComponent::CameraComponent(CameraType type, float fov, float nearPlane, float farPlane)
        : m_type(type),
        m_position(0.0f, 0.0f, 10.0f),
        m_target(0.0f, 0.0f, 0.0f),
        m_fov(fov),
        m_aspectRatio(16.0f / 9.0f),
        m_nearPlane(nearPlane),
        m_farPlane(farPlane),
        m_yaw(-90.0f),
        m_pitch(0.0f),
        m_moveSpeed(5.0f),
        m_lookSensitivity(0.1f)
    {
        UpdateVectors();
        UpdateProjection();
    }

    void CameraComponent::OnUpdate(float deltaTime)
    {
        // Camera update logic would go here
        // For example, follow camera logic
        UpdateVectors();
    }

    glm::mat4 CameraComponent::GetViewMatrix() const
    {
        return glm::lookAt(m_position, m_position + m_forward, m_up);
    }

    glm::vec3 CameraComponent::GetPosition() const
    {
        return m_position;
    }

    void CameraComponent::Move(const glm::vec3& movement)
    {
        m_position += movement;
    }

    void CameraComponent::LookAt(const glm::vec3& target)
    {
        m_target = target;
        glm::vec3 direction = glm::normalize(target - m_position);
        m_pitch = glm::degrees(asin(direction.y));
        m_yaw = glm::degrees(atan2(direction.z, direction.x)) - 90.0f;
        UpdateVectors();
    }

    void CameraComponent::Rotate(float yaw, float pitch)
    {
        m_yaw += yaw * m_lookSensitivity;
        m_pitch += pitch * m_lookSensitivity;

        // Constrain pitch
        if (m_pitch > 89.0f) m_pitch = 89.0f;
        if (m_pitch < -89.0f) m_pitch = -89.0f;

        UpdateVectors();
    }

    void CameraComponent::UpdateProjection()
    {
        m_projectionMatrix = glm::perspective(
            glm::radians(m_fov),
            m_aspectRatio,
            m_nearPlane,
            m_farPlane
        );
    }

    void CameraComponent::UpdateVectors()
    {
        // Calculate new forward vector
        glm::vec3 forward;
        forward.x = cos(glm::radians(m_yaw)) * cos(glm::radians(m_pitch));
        forward.y = sin(glm::radians(m_pitch));
        forward.z = sin(glm::radians(m_yaw)) * cos(glm::radians(m_pitch));
        m_forward = glm::normalize(forward);

        // Re-calculate right and up vectors
        m_right = glm::normalize(glm::cross(m_forward, glm::vec3(0.0f, 1.0f, 0.0f)));
        m_up = glm::normalize(glm::cross(m_right, m_forward));
    }
}