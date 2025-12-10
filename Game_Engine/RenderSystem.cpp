#include "RenderSystem.h"

namespace ENGINE
{
    RenderSystem::RenderSystem()
    {
        // Create default shader
        m_defaultShader = std::make_shared<Shader>();
    }

    void RenderSystem::Initialize(int width, int height)
    {
        // Setup projection matrix
        m_projectionMatrix = glm::perspective(45.0f, static_cast<float>(width) / static_cast<float>(height), 0.1f, 100.0f);

        // Setup default view matrix
        m_viewMatrix = glm::lookAt(
            glm::vec3(0.0f, 0.0f, 10.0f), // Camera position
            glm::vec3(0.0f, 0.0f, 0.0f),  // Look at position
            glm::vec3(0.0f, 1.0f, 0.0f)   // Up vector
        );

        m_cameraPosition = glm::vec3(0.0f, 0.0f, 10.0f);
    }

    void RenderSystem::SetViewMatrix(const glm::mat4& viewMatrix)
    {
        m_viewMatrix = viewMatrix;
    }

    void RenderSystem::SetProjectionMatrix(const glm::mat4& projectionMatrix)
    {
        m_projectionMatrix = projectionMatrix;
    }

    void RenderSystem::SetShaderManager(std::shared_ptr<ShaderManager> shaderManager)
    {
        m_shaderManager = shaderManager;
    }

    void RenderSystem::DrawEntities(const std::vector<EntityPtr>& entities)
    {
        if (!m_defaultShader)
        {
            std::cerr << "RenderSystem: No default shader!" << std::endl;
            return;
        }

        // Separate opaque and transparent entities
        std::vector<EntityPtr> opaqueEntities;
        std::vector<EntityPtr> transparentEntities;

        for (auto& entity : entities)
        {
            if (!entity->IsAlive()) continue;

            auto renderComp = entity->GetComponent<RenderComponent>();
            if (!renderComp) continue;

            if (renderComp->IsTransparent())
            {
                transparentEntities.push_back(entity);
            }
            else
            {
                opaqueEntities.push_back(entity);
            }
        }

        // Draw opaque entities first
        for (auto& entity : opaqueEntities)
        {
            DrawEntity(entity);
        }

        // Sort and draw transparent entities
        SortTransparentEntities(transparentEntities);
        for (auto& entity : transparentEntities)
        {
            DrawEntity(entity);
        }
    }

    void RenderSystem::DrawEntity(EntityPtr entity)
    {
        auto renderComp = entity->GetComponent<RenderComponent>();
        auto transformComp = entity->GetComponent<TransformComponent>();

        if (!renderComp || !transformComp) return;

        auto model = renderComp->GetModel();
        auto texture = renderComp->GetTexture();

        if (!model) return;

        // Get shader (use default if none specified)
        std::shared_ptr<Shader> shader = renderComp->GetShader();
        if (!shader)
        {
            shader = m_defaultShader;
        }
        
        std::string shaderName = renderComp->GetShaderName();

        // Bind VAO
        GLuint vaoId = model->vao_id();
        glBindVertexArray(vaoId);

        // Bind texture if available
        if (texture)
        {
            glBindTexture(GL_TEXTURE_2D, texture->id());
        }

        // Calculate model matrix
        glm::mat4 modelMatrix = transformComp->GetModelMatrix();

        // Set shader uniforms
        shader->Use();
        shader->SetUniform("uModel", modelMatrix);
        shader->SetUniform("uView", m_viewMatrix);
        shader->SetUniform("uProjection", m_projectionMatrix);

        // Set additional uniforms through shader manager if available
        if (m_shaderManager)
        {
            // You might want to associate shaders with entities in a better way
            m_shaderManager->SetShaderUniforms(shaderName);
        }

        // Draw the model
        glDrawArrays(GL_TRIANGLES, 0, model->vertex_count());

        // Cleanup
        glBindVertexArray(0);
        glBindTexture(GL_TEXTURE_2D, 0);
    }

    void RenderSystem::SortTransparentEntities(std::vector<EntityPtr>& entities)
    {
        std::sort(entities.begin(), entities.end(),
            [this](const EntityPtr& a, const EntityPtr& b) {
                auto transformA = a->GetComponent<TransformComponent>();
                auto transformB = b->GetComponent<TransformComponent>();

                if (!transformA || !transformB) return false;

                float distA = glm::distance(transformA->GetPosition(), m_cameraPosition);
                float distB = glm::distance(transformB->GetPosition(), m_cameraPosition);

                return distA > distB; // Sort farthest to nearest
            });
    }

    void RenderSystem::Clear(float r, float g, float b, float a)
    {
        glClearColor(r, g, b, a);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    }
}