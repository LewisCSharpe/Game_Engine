#pragma once

#include "Core.h"
#include "RenderComponent.h"
#include "TransformComponent.h"
#include "Shader.h"
#include "ShaderManager.h"
#include "ShaderUniformComponent.h"
#include "Entity.h"
#include "Model.h"
#include "Texture.h"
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
        void SetViewMatrix(const glm::mat4& viewMatrix);
        void SetProjectionMatrix(const glm::mat4& projectionMatrix);
        void SetShaderManager(std::shared_ptr<ShaderManager> shaderManager);

        void DrawEntities(const std::vector<EntityPtr>& entities);

        void Clear(float r = 0.1f, float g = 0.1f, float b = 0.1f, float a = 1.0f);

    private:
        void DrawEntity(EntityPtr entity);
        void SortTransparentEntities(std::vector<EntityPtr>& entities);

        std::string m_shaderName;
        glm::mat4 m_viewMatrix;
        glm::mat4 m_projectionMatrix;
        std::shared_ptr<Shader> m_defaultShader;
        std::shared_ptr<ShaderManager> m_shaderManager;
        glm::vec3 m_cameraPosition;
    };
}
