#pragma once

#include "Core.h"
#include "RenderComponent.h"
#include "TransformComponent.h"
#include "CameraComponent.h"
#include "Shader.h"
#include "ResourceManager.h"
#include "ShaderUniformComponent.h"
#include "GameObject.h"
#include "Model.h"
#include "Texture.h"
#include "RenderTexture.h"
#include "LightingSystem.h"
#include "ShadowMap.h"
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <glm/ext.hpp>
#include <memory>
#include <algorithm>
#include <string>
#include <array>

namespace ENGINE
{
    /**
     * @brief Render system for drawing all renderable entities
     */
    class RenderSystem
    {
    public:
        RenderSystem();

        /**
         * @brief Initialize render system
         */
        void Initialize(int width, int height);
        
        /**
         * @brief Set active camera GameObject
         */
        void SetActiveCamera(GameObjectPtr camera);
        /**
         * @brief Get active camera GameObject
         */
        GameObjectPtr GetActiveCamera() const { return m_activeCamera; }
        
        /**
         * @brief Set view matrix 
         */
        void SetViewMatrix(const glm::mat4& viewMatrix);
        /**
         * @brief Set projection matrix
         */
        void SetProjectionMatrix(const glm::mat4& projectionMatrix);

        /**
         * @brief Draw all entities
         */
        void DrawEntities(const std::vector<GameObjectPtr>& gameObjects);

        /**
         * @brief Clear screen
         */
        void Clear(float r = 0.1f, float g = 0.1f, float b = 0.1f, float a = 1.0f);

        /**
         * @brief Set render texture for scene rendering
         */
        void SetRenderTexture(std::shared_ptr<RenderTexture> renderTexture);
        /**
         * @brief Begin scene rendering
         */
        void BeginSceneRender(ScenePtr scene = nullptr);
        /**
         * @brief End scene rendering
         */
        void EndSceneRender();
        /**
         * @brief Resize render texture
         */
        void ResizeRenderTexture(int width, int height);
        /**
         * @brief Get render texture
         */
        std::shared_ptr<RenderTexture> GetRenderTexture() const { return m_renderTexture; }

        /**
         * @brief Update camera matrices from active camera
         */
        void UpdateCameraMatrices();

        /**
         * @brief Enable or disable shadow mapping
         */
        void SetShadowEnabled(bool enabled);
        /**
         * @brief Check if shadow mapping is enabled
         */
        bool IsShadowEnabled() const { return m_shadowEnabled; }
        /**
         * @brief Set shadow map resolution
         */
        void SetShadowResolution(int resolution);
        /**
         * @brief Get shadow map resolution
         */
        int GetShadowResolution() const { return (m_shadowMaps[0] && m_shadowMaps[0]->IsValid()) ? m_shadowMaps[0]->GetResolution() : m_shadowResolution; }

    private:
        /**
         * @brief Draw single entity
         */
        void DrawEntity(GameObjectPtr gameObject);
        /**
         * @brief Draw entity shadow
         */
        void DrawEntityShadow(GameObjectPtr gameObject, std::shared_ptr<Shader> shadowShader, const glm::mat4& lightView, const glm::mat4& lightProjection);
        /**
         * @brief Render shadow pass
         */
        void RenderShadowPass(const std::vector<GameObjectPtr>& gameObjects);
        /**
         * @brief Sort transparent entities
         */
        void SortTransparentEntities(std::vector<GameObjectPtr>& gameObjects);

        GameObjectPtr m_activeCamera;
        bool m_useManualMatrices = false; 
        
        std::string m_shaderName;
        glm::mat4 m_viewMatrix;
        glm::mat4 m_projectionMatrix;
        std::shared_ptr<Shader> m_defaultShader;
        glm::vec3 m_cameraPosition;

        std::shared_ptr<RenderTexture> m_renderTexture;
        int m_width;
        int m_height;

        static constexpr int MAX_SHADOW_LIGHTS = 8;
        std::array<std::shared_ptr<ShadowMap>, MAX_SHADOW_LIGHTS> m_shadowMaps;
        int m_shadowLightCount = 0;  // Number of active shadow casting lights
        bool m_shadowEnabled = false;
        int m_shadowResolution = 2048; 
        std::shared_ptr<Shader> m_shadowShader;
    };
}
