#pragma once

#include <GL/glew.h>
#include <glm/glm.hpp>
#include <glm/ext.hpp>

namespace ENGINE
{
    /**
     * @brief Shadow map for shadow mapping implementation
     * Manages framebuffer with depth texture for shadow rendering
     */
    class ShadowMap
    {
    public:
        ShadowMap();
        ~ShadowMap();

        // Disable copy constructor and assignment
        ShadowMap(const ShadowMap&) = delete;
        ShadowMap& operator=(const ShadowMap&) = delete;

        /**
         * @brief Create shadow map with specified resolution (square)
         * @param resolution Resolution for both width and height (e.g., 2000 = 2000x2000)
         * @return True if creation was successful
         */
        bool Create(int resolution);

        /**
         * @brief Bind shadow map framebuffer for shadow pass rendering
         */
        void Bind();

        /**
         * @brief Unbind shadow map framebuffer (bind default framebuffer 0)
         */
        void Unbind();

        /**
         * @brief Get the depth texture ID for sampling in shaders
         * @return OpenGL texture ID
         */
        GLuint GetDepthTexture() const { return m_depthTexture; }

        /**
         * @brief Get the light space matrix (view-projection from light's perspective)
         * @return Light space matrix
         */
        const glm::mat4& GetLightSpaceMatrix() const { return m_lightSpaceMatrix; }

        /**
         * @brief Update the light space matrix from light position and direction
         * @param lightPosition Position of the light
         * @param lightDirection Direction the light is facing (normalized)
         * @param orthoSize Size of the orthographic projection (half-width/height)
         * @param nearPlane Near plane distance
         * @param farPlane Far plane distance
         */
        void UpdateLightSpaceMatrix(
            const glm::vec3& lightPosition,
            const glm::vec3& lightDirection,
            float orthoSize,
            float nearPlane = 0.1f,
            float farPlane = 100.0f
        );

        /**
         * @brief Resize the shadow map
         * @param resolution New resolution (square)
         */
        void Resize(int resolution);

        /**
         * @brief Get the resolution of the shadow map
         * @return Resolution (same for width and height)
         */
        int GetResolution() const { return m_resolution; }

        /**
         * @brief Check if the shadow map is valid
         * @return True if shadow map is valid and ready to use
         */
        bool IsValid() const { return m_fbo != 0 && m_valid; }

        /**
         * @brief Cleanup OpenGL resources
         */
        void Cleanup();

    private:
        GLuint m_fbo;              // Framebuffer object
        GLuint m_depthTexture;     // Depth texture attachment
        int m_resolution;          // Square resolution (width = height)
        glm::mat4 m_lightSpaceMatrix;  // Light space view-projection matrix
        bool m_valid;              // Whether shadow map is valid
    };
}
