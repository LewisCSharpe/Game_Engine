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
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <glm/ext.hpp>
#include <memory>
#include <algorithm>
#include <string>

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

    private:
        void DrawEntity(GameObjectPtr gameObject);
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
    };
}
