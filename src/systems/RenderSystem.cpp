#include "RenderSystem.h"

namespace ENGINE
{
    RenderSystem::RenderSystem()
        : m_width(0)
        , m_height(0)
    {
        // Create default shader
        //m_defaultShader = std::make_shared<Shader>();
        m_defaultShader = ENGINE::ResourceManager::GetInstance().GetShader("Default");
    }

    void RenderSystem::Initialize(int width, int height)
    {
        m_width = width;
        m_height = height;

        // Setup projection matrix
        m_projectionMatrix = glm::perspective(45.0f, static_cast<float>(width) / static_cast<float>(height), 0.1f, 100.0f);

        // Setup default view matrix
        m_viewMatrix = glm::lookAt(
            glm::vec3(0.0f, 0.0f, 10.0f), // Camera position
            glm::vec3(0.0f, 0.0f, 0.0f),  // Look at position
            glm::vec3(0.0f, 1.0f, 0.0f)   // Up vector
        );

        m_cameraPosition = glm::vec3(0.0f, 0.0f, 10.0f);

        // Create render texture for scene rendering
        m_renderTexture = std::make_shared<RenderTexture>();
        if (!m_renderTexture->Create(width, height))
        {
            std::cerr << "RenderSystem: Failed to create render texture!" << std::endl;
        }
    }

    void RenderSystem::SetViewMatrix(const glm::mat4& viewMatrix)
    {
        m_viewMatrix = viewMatrix;
    }

    void RenderSystem::SetProjectionMatrix(const glm::mat4& projectionMatrix)
    {
        m_projectionMatrix = projectionMatrix;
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
        auto uniformComp = entity->GetComponent<ShaderUniformComponent>();

        if (!renderComp || !transformComp) return;

        auto model = renderComp->GetModel();
        auto texture = renderComp->GetTexture();
        std::string shaderName = renderComp->GetShaderName();

        if (!model)
        {
            std::cerr << "Model could not be loaded into draw" << std::endl;
            return;
        }

        try
        {
            // Get shader (use default if none specified)
            std::shared_ptr<Shader> drawShader = renderComp->GetShader();
            if (!drawShader)
            {
                drawShader = m_defaultShader;
            }

            // Bind VAO
            GLuint vaoId = model->vao_id();
            glBindVertexArray(vaoId);

            // Calculate model matrix
            glm::mat4 modelMatrix = transformComp->GetModelMatrix();

            // Set shader uniforms
            drawShader->Use();
            drawShader->SetUniform("uModel", modelMatrix);
            drawShader->SetUniform("uView", m_viewMatrix);
            drawShader->SetUniform("uProjection", m_projectionMatrix);

            // Bind texture if available
            if (texture)
            {
                glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_2D, texture->id());
                // Set texture uniform (most shaders use uTexture or similar)
                drawShader->SetUniform("uTexture", 0);
            }

            // Apply custom enitity specific uniforms through ShaderUniformComponent
            if (uniformComp)
            {
                // Only apply if shader names match (or uniform comp has no specific shader)
                if (uniformComp->GetShaderName().empty() || uniformComp->GetShaderName() == shaderName)
                {
                    uniformComp->ApplyUniforms(drawShader);
                }
            }

            // Draw the model
            glDrawArrays(GL_TRIANGLES, 0, model->vertex_count());

            // Cleanup
            glBindVertexArray(0);
            glBindTexture(GL_TEXTURE_2D, 0);
        }
        catch (const std::exception& e)
        {
            std::cerr << "RenderSystem: Error drawing entity: " << e.what() << std::endl;
            glBindVertexArray(0);
            glBindTexture(GL_TEXTURE_2D, 0);
            return;
        }
        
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

    void RenderSystem::SetRenderTexture(std::shared_ptr<RenderTexture> renderTexture)
    {
        m_renderTexture = renderTexture;
        if (renderTexture)
        {
            m_width = renderTexture->GetWidth();
            m_height = renderTexture->GetHeight();
        }
    }

    void RenderSystem::BeginSceneRender()
    {
        if (m_renderTexture && m_renderTexture->IsValid())
        {
            m_renderTexture->Bind();
            glViewport(0, 0, m_renderTexture->GetWidth(), m_renderTexture->GetHeight());
        }
        else
        {
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            glViewport(0, 0, m_width, m_height);
        }

        Clear(0.1f, 0.1f, 0.1f, 1.0f);
    }

    void RenderSystem::EndSceneRender()
    {
        if (m_renderTexture && m_renderTexture->IsValid())
        {
            m_renderTexture->Unbind();
        }
        else
        {
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
        }

        // Restore viewport (in case it was changed)
        glViewport(0, 0, m_width, m_height);
    }

    void RenderSystem::ResizeRenderTexture(int width, int height)
    {
        m_width = width;
        m_height = height;

        if (m_renderTexture)
        {
            m_renderTexture->Resize(width, height);
        }

        // Update projection matrix
        if (height > 0)
        {
            m_projectionMatrix = glm::perspective(45.0f, static_cast<float>(width) / static_cast<float>(height), 0.1f, 100.0f);
        }
    }
}