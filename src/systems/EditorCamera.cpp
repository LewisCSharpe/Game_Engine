#include "EditorCamera.h"
#include <algorithm>

namespace ENGINE
{
    EditorCamera::EditorCamera()
    {
        UpdateVectors();
        UpdateProjection();
    }

    void EditorCamera::Update(float deltaTime, bool rightMouseDown, float mouseDeltaX, float mouseDeltaY,
                              bool wPressed, bool aPressed, bool sPressed, bool dPressed,
                              bool qPressed, bool ePressed, bool shiftPressed)
    {
        // Handle rotation (only when right mouse button is held)
        if (rightMouseDown)
        {
            m_yaw += mouseDeltaX * m_lookSensitivity;
            // Invert Y axis so moving mouse up tilts camera up (more intuitive)
            m_pitch -= mouseDeltaY * m_lookSensitivity;

            // Constrain pitch to prevent gimbal lock
            m_pitch = std::clamp(m_pitch, -89.0f, 89.0f);

            UpdateVectors();
        }

        // Handle movement
        glm::vec3 moveDirection(0.0f);

        if (wPressed) moveDirection += m_forward;
        if (sPressed) moveDirection -= m_forward;
        if (dPressed) moveDirection += m_right;
        if (aPressed) moveDirection -= m_right;
        if (ePressed) moveDirection += m_worldUp;
        if (qPressed) moveDirection -= m_worldUp;

        // Normalize movement direction if moving in multiple directions
        if (glm::length(moveDirection) > 0.0f)
        {
            moveDirection = glm::normalize(moveDirection);
            float currentSpeed = m_moveSpeed;
            if (shiftPressed)
            {
                currentSpeed *= m_speedMultiplier;
            }
            m_position += moveDirection * currentSpeed * deltaTime;
        }
    }

    glm::mat4 EditorCamera::GetViewMatrix() const
    {
        return glm::lookAt(m_position, m_position + m_forward, m_up);
    }

    void EditorCamera::SetAspectRatio(float aspect)
    {
        m_aspectRatio = aspect;
        UpdateProjection();
    }

    void EditorCamera::UpdateProjection()
    {
        m_projectionMatrix = glm::perspective(
            glm::radians(m_fov),
            m_aspectRatio,
            m_nearPlane,
            m_farPlane
        );
    }

    void EditorCamera::UpdateVectors()
    {
        // Calculate forward vector from yaw and pitch
        glm::vec3 forward;
        forward.x = cos(glm::radians(m_yaw)) * cos(glm::radians(m_pitch));
        forward.y = sin(glm::radians(m_pitch));
        forward.z = sin(glm::radians(m_yaw)) * cos(glm::radians(m_pitch));
        m_forward = glm::normalize(forward);

        // Calculate right and up vectors
        m_right = glm::normalize(glm::cross(m_forward, m_worldUp));
        m_up = glm::normalize(glm::cross(m_right, m_forward));
    }
}
