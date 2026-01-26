#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace ENGINE
{
    /**
     * @brief Flying camera for the editor scene view
     * Controlled with right-click + mouse drag for rotation, WASD for movement, Q/E for up/down
     */
    class EditorCamera
    {
    public:
        EditorCamera();
        ~EditorCamera() = default;

        /**
         * @brief Update camera based on input
         */
        void Update(float deltaTime, bool rightMouseDown, float mouseDeltaX, float mouseDeltaY,
            bool wPressed, bool aPressed, bool sPressed, bool dPressed,
            bool qPressed, bool ePressed, bool shiftPressed);

        /**
         * @brief Get view matrix
         */
        glm::mat4 GetViewMatrix() const;
        /**
         * @brief Get projection matrix
         */
        glm::mat4 GetProjectionMatrix() const { return m_projectionMatrix; }

        /**
         * @brief Set camera position
         */
        void SetPosition(const glm::vec3& position) { m_position = position; }
        /**
         * @brief Get camera position
         */
        glm::vec3 GetPosition() const { return m_position; }

        /**
         * @brief Set aspect ratio
         */
        void SetAspectRatio(float aspect);
        /**
         * @brief Set field of view
         */
        void SetFOV(float fov) { m_fov = fov; UpdateProjection(); }
        /**
         * @brief Set near and far plane distances
         */
        void SetNearFar(float nearPlane, float farPlane) { m_nearPlane = nearPlane; m_farPlane = farPlane; UpdateProjection(); }

    private:
        /**
         * @brief Update projection matrix
         */
        void UpdateProjection();
        /**
         * @brief Update camera direction vectors
         */
        void UpdateVectors();

        glm::vec3 m_position = glm::vec3(0.0f, 0.0f, 10.0f);
        glm::vec3 m_forward = glm::vec3(0.0f, 0.0f, -1.0f);
        glm::vec3 m_right = glm::vec3(1.0f, 0.0f, 0.0f);
        glm::vec3 m_up = glm::vec3(0.0f, 1.0f, 0.0f);
        glm::vec3 m_worldUp = glm::vec3(0.0f, 1.0f, 0.0f);

        float m_yaw = -90.0f;      // Rotation around Y axis (left / right)
        float m_pitch = 0.0f;      // Rotation around X axis (up / down)

        float m_moveSpeed = 10.0f;
        float m_speedMultiplier = 3.0f;  // Speed multiplier when shift is held
        float m_lookSensitivity = 0.1f;

        glm::mat4 m_projectionMatrix;
        float m_fov = 45.0f;
        float m_aspectRatio = 16.0f / 9.0f;
        float m_nearPlane = 0.1f;
        float m_farPlane = 100.0f;
    };
}
