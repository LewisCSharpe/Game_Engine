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

        void Initialize(int width, int height);
        
        // Camera management (use camera GameObjects instead)
        void SetActiveCamera(GameObjectPtr camera);
        GameObjectPtr GetActiveCamera() const { return m_activeCamera; }
        
        // Legacy methods (deprecated - cameras should use GameObjects now)
        void SetViewMatrix(const glm::mat4& viewMatrix);  // Deprecated
        void SetProjectionMatrix(const glm::mat4& projectionMatrix);  // Deprecated

        void DrawEntities(const std::vector<GameObjectPtr>& gameObjects);

        void Clear(float r = 0.1f, float g = 0.1f, float b = 0.1f, float a = 1.0f);

        // Render texture support
        void SetRenderTexture(std::shared_ptr<RenderTexture> renderTexture);
        void BeginSceneRender(ScenePtr scene = nullptr);
        void EndSceneRender();
        void ResizeRenderTexture(int width, int height);
        std::shared_ptr<RenderTexture> GetRenderTexture() const { return m_renderTexture; }

        // Public method to force camera matrix update (useful for game mode)
        void UpdateCameraMatrices();  // Update view/projection from active camera

        // Shadow mapping settings
        void SetShadowEnabled(bool enabled);
        bool IsShadowEnabled() const { return m_shadowEnabled; }
        void SetShadowResolution(int resolution);
        int GetShadowResolution() const { return (m_shadowMaps[0] && m_shadowMaps[0]->IsValid()) ? m_shadowMaps[0]->GetResolution() : m_shadowResolution; }

    private:
        void DrawEntity(GameObjectPtr gameObject);
        void DrawEntityShadow(GameObjectPtr gameObject, std::shared_ptr<Shader> shadowShader, const glm::mat4& lightView, const glm::mat4& lightProjection);
        void RenderShadowPass(const std::vector<GameObjectPtr>& gameObjects);
        void SortTransparentEntities(std::vector<GameObjectPtr>& gameObjects);

        GameObjectPtr m_activeCamera;
        bool m_useManualMatrices = false;  // Flag to prevent UpdateCameraMatrices() from overwriting manually set matrices
        
        std::string m_shaderName;
        glm::mat4 m_viewMatrix;
        glm::mat4 m_projectionMatrix;
        std::shared_ptr<Shader> m_defaultShader;
        glm::vec3 m_cameraPosition;

        // Render texture for scene rendering
        std::shared_ptr<RenderTexture> m_renderTexture;
        int m_width;
        int m_height;

        // Shadow mapping (support up to 8 shadow-casting lights)
        // Limited by GPU varying output limit (8 vec4s = 32 components, safe for all GPUs)
        static constexpr int MAX_SHADOW_LIGHTS = 8;
        std::array<std::shared_ptr<ShadowMap>, MAX_SHADOW_LIGHTS> m_shadowMaps;
        int m_shadowLightCount = 0;  // Number of active shadow-casting lights
        bool m_shadowEnabled = false;
        int m_shadowResolution = 2048;  // Stored resolution setting (used when enabling shadows)
        std::shared_ptr<Shader> m_shadowShader;
    };
}
