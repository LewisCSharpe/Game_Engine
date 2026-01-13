#include "RenderSystem.h"

namespace ENGINE
{
    RenderSystem::RenderSystem()
        : m_width(0)
        , m_height(0)
    {
    }

    void RenderSystem::Initialize(int width, int height)
    {
        m_width = width;
        m_height = height;

        // Load default shader (resources should be loaded by now)
        m_defaultShader = ENGINE::ResourceManager::GetInstance().GetShader("Default");
        if (!m_defaultShader)
        {
            std::cerr << "RenderSystem: Warning - Default shader not found in ResourceManager!" << std::endl;
        }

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

    void RenderSystem::SetActiveCamera(GameObjectPtr camera)
    {
        if (camera && camera->HasComponent<CameraComponent>())
        {
            m_activeCamera = camera;
            m_useManualMatrices = false;  // Clear manual matrices flag when setting GameObject camera
            UpdateCameraMatrices();
        }
        else if (camera == nullptr)
        {
            // Explicitly clearing the camera - allow manual matrices to be set
            m_activeCamera = nullptr;
            // Don't clear m_useManualMatrices here - allow manual matrices to persist
        }
        else
        {
            std::cerr << "RenderSystem: Attempted to set camera GameObject without CameraComponent" << std::endl;
        }
    }

    void RenderSystem::UpdateCameraMatrices()
    {
        // Don't overwrite manually set matrices (e.g., editor camera)
        if (m_useManualMatrices)
        {
            return;
        }
        
        if (m_activeCamera)
        {
            auto cameraComp = m_activeCamera->GetComponent<CameraComponent>();
            if (cameraComp)
            {
                m_viewMatrix = cameraComp->GetViewMatrix();
                m_projectionMatrix = cameraComp->GetProjectionMatrix();
                
                // Update camera position for sorting
                auto transformComp = m_activeCamera->GetComponent<TransformComponent>();
                if (transformComp)
                {
                    m_cameraPosition = transformComp->GetPosition();
                }
                else
                {
                    m_cameraPosition = cameraComp->GetPosition();
                }
                
                // Debug: Log camera matrices (only occasionally)
                static int frameCount = 0;
                frameCount++;
                if (frameCount % 60 == 0)
                {
                    glm::vec3 pos = m_cameraPosition;
                    glm::vec3 forward = cameraComp->GetForward();
                    std::cout << "RenderSystem: Camera position: (" << pos.x << ", " << pos.y << ", " << pos.z << ")" << std::endl;
                    std::cout << "RenderSystem: Camera forward: (" << forward.x << ", " << forward.y << ", " << forward.z << ")" << std::endl;
                }
            }
        }
    }

    void RenderSystem::SetViewMatrix(const glm::mat4& viewMatrix)
    {
        // Deprecated: Use camera GameObjects instead
        m_viewMatrix = viewMatrix;
        m_useManualMatrices = true;  // Flag that matrices were manually set
    }

    void RenderSystem::SetProjectionMatrix(const glm::mat4& projectionMatrix)
    {
        // Deprecated: Use camera GameObjects instead
        m_projectionMatrix = projectionMatrix;
        m_useManualMatrices = true;  // Flag that matrices were manually set
    }

    void RenderSystem::DrawEntities(const std::vector<GameObjectPtr>& gameObjects)
    {
        if (!m_defaultShader)
        {
            std::cerr << "RenderSystem: No default shader!" << std::endl;
            return;
        }

        // Find active camera if not set, or search for camera in gameObjects
        // BUT: Don't auto-find cameras if manual matrices are set (editor mode)
        if (!m_activeCamera && !m_useManualMatrices)
        {
            // Search for first GameObject with CameraComponent
            // Only do this if we're not using manually set matrices (editor camera)
            for (auto& gameObject : gameObjects)
            {
                if (gameObject->IsAlive() && gameObject->HasComponent<CameraComponent>())
                {
                    SetActiveCamera(gameObject);
                    break;
                }
            }
        }

        // Update camera matrices from active camera (only if activeCamera is set)
        // If m_useManualMatrices is true, this will skip updating (preserving editor camera matrices)
        UpdateCameraMatrices();

        // Separate opaque and transparent game objects
        std::vector<GameObjectPtr> opaqueGameObjects;
        std::vector<GameObjectPtr> transparentGameObjects;

        for (auto& gameObject : gameObjects)
        {
            if (!gameObject->IsAlive()) continue;

            auto renderComp = gameObject->GetComponent<RenderComponent>();
            if (!renderComp) continue;

            if (renderComp->IsTransparent())
            {
                transparentGameObjects.push_back(gameObject);
            }
            else
            {
                opaqueGameObjects.push_back(gameObject);
            }
        }

        // Draw opaque game objects first
        int drawnCount = 0;
        for (auto& gameObject : opaqueGameObjects)
        {
            DrawEntity(gameObject);
            drawnCount++;
        }

        // Sort and draw transparent game objects
        SortTransparentEntities(transparentGameObjects);
        for (auto& gameObject : transparentGameObjects)
        {
            DrawEntity(gameObject);
            drawnCount++;
        }
        
        // Debug: Log drawing (only once per second to avoid spam)
        static float lastLogTime = 0.0f;
        static int frameCount = 0;
        frameCount++;
        // Only log every 60 frames (roughly once per second at 60fps)
        if (frameCount % 60 == 0)
        {
            std::cout << "RenderSystem: Drew " << drawnCount << " entities (opaque: " << opaqueGameObjects.size() 
                      << ", transparent: " << transparentGameObjects.size() << ")" << std::endl;
        }
    }

    void RenderSystem::DrawEntity(GameObjectPtr gameObject)
    {
        auto renderComp = gameObject->GetComponent<RenderComponent>();
        auto transformComp = gameObject->GetComponent<TransformComponent>();
        auto uniformComp = gameObject->GetComponent<ShaderUniformComponent>();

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
            
            // Debug: Log matrices and verify object is in view (only occasionally for first object)
            static int drawCount = 0;
            drawCount++;
            if (drawCount == 1)
            {
                // Log camera matrices to verify they're correct
                glm::vec4 testPoint(0.0f, 0.0f, 0.0f, 1.0f);  // Origin
                glm::vec4 worldPos = modelMatrix * testPoint;
                glm::vec4 viewPos = m_viewMatrix * worldPos;
                glm::vec4 clipSpace = m_projectionMatrix * viewPos;
                
                // Normalize clip space to NDC
                if (clipSpace.w != 0.0f)
                {
                    clipSpace /= clipSpace.w;
                }
                
                std::cout << "RenderSystem: Object world pos: (" << worldPos.x << ", " << worldPos.y << ", " << worldPos.z << ")" << std::endl;
                std::cout << "RenderSystem: Object view pos: (" << viewPos.x << ", " << viewPos.y << ", " << viewPos.z << ")" << std::endl;
                std::cout << "RenderSystem: Object clip space (NDC): (" << clipSpace.x << ", " << clipSpace.y << ", " << clipSpace.z << ")" << std::endl;
                
                // Check if object is in view frustum (should be between -1 and 1 in NDC)
                if (clipSpace.x >= -1.0f && clipSpace.x <= 1.0f && 
                    clipSpace.y >= -1.0f && clipSpace.y <= 1.0f &&
                    clipSpace.z >= -1.0f && clipSpace.z <= 1.0f)
                {
                    std::cout << "RenderSystem: Object is in view frustum!" << std::endl;
                }
                else
                {
                    std::cout << "RenderSystem: WARNING - Object is OUTSIDE view frustum!" << std::endl;
                }
            }

            // Bind texture if available
            if (texture)
            {
                glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_2D, texture->id());
                // Set texture uniform (most shaders use uTexture or similar)
                drawShader->SetUniform("uTexture", 0);
            }

            // Apply custom entity specific uniforms through ShaderUniformComponent
            if (uniformComp)
            {
                // Apply uniforms if shader name matches (or uniform comp has no specific shader)
                std::string uniformShaderName = uniformComp->GetShaderName();
                if (uniformShaderName.empty() || uniformShaderName == shaderName)
                {
                    // Ensure shader is bound before applying uniforms
                    drawShader->Use();
                    uniformComp->ApplyUniforms(drawShader);
                }
            }

            // Draw the model
            glDrawArrays(GL_TRIANGLES, 0, model->vertex_count());
            
            // Check for OpenGL errors after draw
            GLenum error = glGetError();
            if (error != GL_NO_ERROR)
            {
                std::cerr << "RenderSystem: OpenGL error after glDrawArrays: 0x" << std::hex << error << std::dec << std::endl;
            }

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

    void RenderSystem::SortTransparentEntities(std::vector<GameObjectPtr>& gameObjects)
    {
        std::sort(gameObjects.begin(), gameObjects.end(),
            [this](const GameObjectPtr& a, const GameObjectPtr& b) {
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
            
            // Verify framebuffer is bound correctly
            GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
            if (status != GL_FRAMEBUFFER_COMPLETE)
            {
                std::cerr << "ERROR: Render texture framebuffer not complete! Status: 0x" << std::hex << status << std::dec << std::endl;
            }
            
            glViewport(0, 0, m_renderTexture->GetWidth(), m_renderTexture->GetHeight());
            
            // Clear the render texture with a visible color (brighter for testing)
            Clear(0.2f, 0.2f, 0.3f, 1.0f);  // Slightly blue-gray background to verify clearing works
            
            // Debug: Verify we're rendering to the correct framebuffer
            GLint boundFBO = 0;
            glGetIntegerv(GL_FRAMEBUFFER_BINDING, &boundFBO);
            static int frameCount = 0;
            frameCount++;
            if (frameCount % 60 == 0)
            {
                std::cout << "RenderSystem: Rendering to FBO: " << boundFBO << ", viewport: " 
                          << m_renderTexture->GetWidth() << "x" << m_renderTexture->GetHeight() << std::endl;
            }
        }
        else
        {
            std::cerr << "WARNING: Render texture is invalid, rendering to default framebuffer" << std::endl;
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            glViewport(0, 0, m_width, m_height);
            Clear(0.1f, 0.1f, 0.1f, 1.0f);
        }
    }

    void RenderSystem::EndSceneRender()
    {
        if (m_renderTexture && m_renderTexture->IsValid())
        {
            // Verify we're still bound to the render texture before unbinding
            GLint boundFBO = 0;
            glGetIntegerv(GL_FRAMEBUFFER_BINDING, &boundFBO);
            GLuint expectedFBO = m_renderTexture->GetFBO();
            
            if (boundFBO != expectedFBO)
            {
                std::cerr << "WARNING: FBO mismatch before unbind! Expected: " << expectedFBO << ", Got: " << boundFBO << std::endl;
            }
            
            // Flush any pending rendering commands
            glFlush();
            
            m_renderTexture->Unbind();
            
            // Debug: Verify texture was written to (check if we can read from it)
            static int frameCount = 0;
            frameCount++;
            if (frameCount % 60 == 0)
            {
                auto colorTexture = m_renderTexture->GetColorTexture();
                if (colorTexture)
                {
                    std::cout << "RenderSystem: Render texture color texture ID: " << colorTexture->id() << std::endl;
                }
            }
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

        // Update projection matrix (will be overridden by active camera if set)
        if (height > 0)
        {
            m_projectionMatrix = glm::perspective(45.0f, static_cast<float>(width) / static_cast<float>(height), 0.1f, 100.0f);
        }
        
        // Update active camera's aspect ratio if set
        if (m_activeCamera)
        {
            auto cameraComp = m_activeCamera->GetComponent<CameraComponent>();
            if (cameraComp)
            {
                float aspect = static_cast<float>(width) / static_cast<float>(height);
                cameraComp->SetAspectRatio(aspect);
            }
        }
    }
}