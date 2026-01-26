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

        /**
         * @brief Delete copy constructor
         */
        ShadowMap(const ShadowMap&) = delete;
        /**
         * @brief Delete assignment operator
         */
        ShadowMap& operator=(const ShadowMap&) = delete;

        /**
         * @brief Create 2D shadow map with specified resolution (Directional Lights) 
         */
        bool Create(int resolution);

        /**
         * @brief Create cube shadow map with specified resolution (Point Lights)
         */
        bool CreateCube(int resolution);

        /**
         * @brief Bind shadow map framebuffer for shadow pass rendering
         * For cube maps, binds the entire cube map
         */
        void Bind();

        /**
         * @brief Bind specific face of cube shadow map for rendering
         */
        void BindCubeFace(int face);

        /**
         * @brief Unbind shadow map framebuffer (bind default framebuffer 0)
         */
        void Unbind();

        /**
         * @brief Get the depth texture ID for sampling in shaders
         */
        GLuint GetDepthTexture() const { return m_depthTexture; }

        /**
         * @brief Get the light space matrix (view-projection from light's perspective)
         * For directional lights, returns the single light space matrix
         * For point lights, returns the first face matrix (use GetCubeFaceMatrix for specific faces)
         */
        const glm::mat4& GetLightSpaceMatrix() const { return m_lightSpaceMatrix; }

        /**
         * @brief Get light space matrix for specific cube map face
         */
        const glm::mat4& GetCubeFaceMatrix(int face) const;

        /**
         * @brief Get all cube face matrices (for point lights)
         */
        const std::array<glm::mat4, 6>& GetCubeFaceMatrices() const { return m_cubeFaceMatrices; }

        /**
         * @brief Get light position (for point lights)
         */
        const glm::vec3& GetLightPosition() const { return m_lightPosition; }

        /**
         * @brief Update the light space matrix from light position and direction (for directional lights)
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
         */
        void UpdateCubeMatrices(const glm::vec3& lightPosition, float farPlane = 100.0f
        );

        /**
         * @brief Resize the shadow map
         */
        void Resize(int resolution);

        /**
         * @brief Get the resolution of the shadow map
         */
        int GetResolution() const { return m_resolution; }

        /**
         * @brief Check if this is a cube shadow map
         */
        bool IsCubeMap() const { return m_isCubeMap; }

        /**
         * @brief Check if the shadow map is valid
         */
        bool IsValid() const { return m_fbo != 0 && m_valid; }

        /**
         * @brief Cleanup OpenGL resources
         */
        void Cleanup();

    private:
        GLuint m_fbo;            
        GLuint m_depthTexture;     // Depth texture attachment (2D or cube map)
        int m_resolution;     
        bool m_isCubeMap;          // Whether this is a cube map (point light) or 2D map (directional)
        glm::mat4 m_lightSpaceMatrix;  // Light space view-projection matrix (for directional lights)
        std::array<glm::mat4, 6> m_cubeFaceMatrices;  // Light space matrices for each cube face
        glm::vec3 m_lightPosition;  
        bool m_valid;              
    };
}
