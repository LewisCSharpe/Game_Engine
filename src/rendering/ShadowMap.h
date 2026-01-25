#pragma once

#include <GL/glew.h>
#include <glm/glm.hpp>
#include <glm/ext.hpp>
#include <array>

namespace ENGINE
{
    /**
     * @brief Shadow map for shadow mapping implementation
     * Supports both 2D shadow maps (directional lights) and cube shadow maps (point lights)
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
         * @brief Create 2D shadow map with specified resolution (for directional lights)
         * @param resolution Resolution for both width and height (e.g., 2000 = 2000x2000)
         * @return True if creation was successful
         */
        bool Create(int resolution);

        /**
         * @brief Create cube shadow map with specified resolution (for point lights)
         * @param resolution Resolution for each face (e.g., 1024 = 1024x1024 per face)
         * @return True if creation was successful
         */
        bool CreateCube(int resolution);

        /**
         * @brief Bind shadow map framebuffer for shadow pass rendering
         * For cube maps, binds the entire cube map
         */
        void Bind();

        /**
         * @brief Bind specific face of cube shadow map for rendering
         * @param face Face index: 0=+X, 1=-X, 2=+Y, 3=-Y, 4=+Z, 5=-Z
         */
        void BindCubeFace(int face);

        /**
         * @brief Unbind shadow map framebuffer (bind default framebuffer 0)
         */
        void Unbind();

        /**
         * @brief Get the depth texture ID for sampling in shaders
         * Returns cube map texture for point lights, 2D texture for directional lights
         * @return OpenGL texture ID
         */
        GLuint GetDepthTexture() const { return m_depthTexture; }

        /**
         * @brief Get the light space matrix (view-projection from light's perspective)
         * For directional lights, returns the single light space matrix
         * For point lights, returns the first face matrix (use GetCubeFaceMatrix for specific faces)
         * @return Light space matrix
         */
        const glm::mat4& GetLightSpaceMatrix() const { return m_lightSpaceMatrix; }

        /**
         * @brief Get light space matrix for specific cube map face
         * @param face Face index: 0=+X, 1=-X, 2=+Y, 3=-Y, 4=+Z, 5=-Z
         * @return Light space matrix for the specified face
         */
        const glm::mat4& GetCubeFaceMatrix(int face) const;

        /**
         * @brief Get all cube face matrices (for point lights)
         * @return Array of 6 light space matrices
         */
        const std::array<glm::mat4, 6>& GetCubeFaceMatrices() const { return m_cubeFaceMatrices; }

        /**
         * @brief Get light position (for point lights)
         * @return Light position
         */
        const glm::vec3& GetLightPosition() const { return m_lightPosition; }

        /**
         * @brief Update the light space matrix from light position and direction (for directional lights)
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
         * @brief Update cube shadow map matrices for point light
         * @param lightPosition Position of the point light
         * @param farPlane Far plane distance (near plane is always 0.1f)
         */
        void UpdateCubeMatrices(
            const glm::vec3& lightPosition,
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
         * @brief Check if this is a cube shadow map
         * @return True if cube map, false if 2D map
         */
        bool IsCubeMap() const { return m_isCubeMap; }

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
        GLuint m_depthTexture;     // Depth texture attachment (2D or cube map)
        int m_resolution;          // Square resolution (width = height)
        bool m_isCubeMap;          // Whether this is a cube map (point light) or 2D map (directional)
        glm::mat4 m_lightSpaceMatrix;  // Light space view-projection matrix (for directional lights)
        std::array<glm::mat4, 6> m_cubeFaceMatrices;  // Light space matrices for each cube face
        glm::vec3 m_lightPosition;  // Light position (for point lights)
        bool m_valid;              // Whether shadow map is valid
    };
}
