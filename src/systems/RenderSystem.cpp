#include "RenderSystem.h"
#include "Scene.h"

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

        // Shadow maps are created on-demand when shadows are enabled
        // Initialize all shadow map pointers to null
        for (int i = 0; i < MAX_SHADOW_LIGHTS; ++i)
        {
            m_shadowMaps[i].reset();
        }

        // Load shadow shader
        m_shadowShader = ENGINE::ResourceManager::GetInstance().GetShader("ShadowMap");
        if (!m_shadowShader)
        {
            std::cerr << "RenderSystem: Warning - ShadowMap shader not found in ResourceManager!" << std::endl;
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

        // Render shadow pass if shadow mapping is enabled
        if (m_shadowEnabled)
        {
            RenderShadowPass(gameObjects);
        }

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
        for (auto& gameObject : opaqueGameObjects)
        {
            DrawEntity(gameObject);
        }

        // Sort and draw transparent game objects
        SortTransparentEntities(transparentGameObjects);
        for (auto& gameObject : transparentGameObjects)
        {
            DrawEntity(gameObject);
        }
    }

    void RenderSystem::DrawEntity(GameObjectPtr gameObject)
    {
        auto renderComp = gameObject->GetComponent<RenderComponent>();
        auto transformComp = gameObject->GetComponent<TransformComponent>();
        auto uniformComp = gameObject->GetComponent<ShaderUniformComponent>();

        if (!renderComp || !transformComp) return;
        
        // Skip editor-only render components if not in editor mode
        if (renderComp->IsEditorOnly())
        {
            auto core = gameObject->GetCore();
            if (core && !core->IsEditorMode())
            {
                return;  // Don't render editor-only components in game mode
            }
        }

        auto model = renderComp->GetModel();
        auto texture = renderComp->GetTexture();
        std::string shaderName = renderComp->GetShaderName();

        // Only output error if a model path was set but failed to load
        // Don't output error if no model has been selected yet
        if (!model)
        {
            std::string modelPath = renderComp->GetModelPath();
            if (!modelPath.empty())
            {
                std::cerr << "Model could not be loaded into draw: " << modelPath << std::endl;
            }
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
                texture->SetFilter(renderComp->GetTextureFilter());
                glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_2D, texture->id());
                // Set texture uniform (most shaders use uTexture or similar)
                drawShader->SetUniform("uTexture", 0);
            }

            // Set texture tiling uniforms
            bool tilingEnabled = renderComp->IsTextureTilingEnabled();
            glm::vec2 tilingScale = renderComp->GetTextureTilingScale();
            drawShader->SetUniform("uTextureTilingEnabled", tilingEnabled);
            drawShader->SetUniform("uTextureTilingScale", tilingScale);

            // Set lighting uniforms for DiffuseSpecular shader
            if (shaderName == "DiffuseSpecular")
            {
                auto core = gameObject->GetCore();
                if (core)
                {
                    auto lightingSystem = core->GetLightingSystem();
                    if (lightingSystem)
                    {
                        const auto& lights = lightingSystem->GetLights();
                        size_t lightCount = lightingSystem->GetLightCount();
                        
                        // Set light count
                        drawShader->SetUniform("uLightCount", static_cast<int>(lightCount));
                        
                        // Set lights (up to 32 as per shader limit)
                        for (size_t i = 0; i < lightCount && i < 32; ++i)
                        {
                            std::string lightIndex = "uLights[" + std::to_string(i) + "]";
                            drawShader->SetUniform(lightIndex + ".position", lights[i].position);
                            drawShader->SetUniform(lightIndex + ".diffuse", lights[i].diffuse);
                            drawShader->SetUniform(lightIndex + ".specular", lights[i].specular);
                            drawShader->SetUniform(lightIndex + ".intensity", lights[i].intensity);
                            drawShader->SetUniform(lightIndex + ".range", lights[i].range);
                        }

                        // Set shadow mapping uniforms if shadow is enabled
                        if (m_shadowEnabled && m_shadowLightCount > 0)
                        {
                            // Set number of shadow-casting lights
                            drawShader->SetUniform("uShadowLightCount", m_shadowLightCount);
                            
                            // Set light space matrices and bind shadow maps
                            for (int i = 0; i < m_shadowLightCount; ++i)
                            {
                                if (m_shadowMaps[i] && m_shadowMaps[i]->IsValid())
                                {
                                    std::string indexStr = std::to_string(i);
                                    drawShader->SetUniform("uLightSpaceMatrices[" + indexStr + "]", m_shadowMaps[i]->GetLightSpaceMatrix());
                                    
                                    // Bind shadow map to texture unit (1, 2, 3, 4)
                                    GLuint textureUnit = GL_TEXTURE1 + i;
                                    glActiveTexture(textureUnit);
                                    glBindTexture(GL_TEXTURE_2D, m_shadowMaps[i]->GetDepthTexture());
                                    drawShader->SetUniform("uShadowMaps[" + indexStr + "]", static_cast<int>(1 + i));
                                }
                            }
                            
                            // Set shadow enabled flag
                            drawShader->SetUniform("uShadowEnabled", true);
                        }
                        else
                        {
                            drawShader->SetUniform("uShadowEnabled", false);
                            drawShader->SetUniform("uShadowLightCount", 0);
                        }
                    }
                }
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

            // Handle backface culling
            bool cullingWasEnabled = glIsEnabled(GL_CULL_FACE) == GL_TRUE;
            if (renderComp->IsBackfaceCullingDisabled())
            {
                glDisable(GL_CULL_FACE);
            }

            // Draw the model
            glDrawArrays(GL_TRIANGLES, 0, model->vertex_count());

            // Restore culling state
            if (renderComp->IsBackfaceCullingDisabled())
            {
                if (cullingWasEnabled)
                {
                    glEnable(GL_CULL_FACE);
                }
            }
            
            // Check for OpenGL errors after draw
            GLenum error = glGetError();
            if (error != GL_NO_ERROR)
            {
                std::cerr << "RenderSystem: OpenGL error after glDrawArrays: 0x" << std::hex << error << std::dec << std::endl;
            }

            // Cleanup
            glBindVertexArray(0);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, 0);
            // Unbind shadow map textures (only unbind the ones we actually used)
            for (int i = 0; i < m_shadowLightCount && i < MAX_SHADOW_LIGHTS; ++i)
            {
                glActiveTexture(GL_TEXTURE1 + i);
                glBindTexture(GL_TEXTURE_2D, 0);
            }
        }
        catch (const std::exception& e)
        {
            std::cerr << "RenderSystem: Error drawing entity: " << e.what() << std::endl;
            glBindVertexArray(0);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, 0);
            // Unbind shadow map textures (only unbind the ones we actually used)
            for (int i = 0; i < m_shadowLightCount && i < MAX_SHADOW_LIGHTS; ++i)
            {
                glActiveTexture(GL_TEXTURE1 + i);
                glBindTexture(GL_TEXTURE_2D, 0);
            }
            return;
        }
        
    }

    void RenderSystem::RenderShadowPass(const std::vector<GameObjectPtr>& gameObjects)
    {
        if (!m_shadowShader)
        {
            return;
        }

        auto core = gameObjects.empty() ? nullptr : gameObjects[0]->GetCore();
        if (!core)
        {
            return;
        }

        auto lightingSystem = core->GetLightingSystem();
        if (!lightingSystem)
        {
            return;
        }

        const auto& lights = lightingSystem->GetLights();
        if (lights.empty())
        {
            // Clean up all shadow maps if no lights exist
            for (int i = 0; i < MAX_SHADOW_LIGHTS; ++i)
            {
                if (m_shadowMaps[i])
                {
                    m_shadowMaps[i]->Cleanup();
                    m_shadowMaps[i].reset();
                }
            }
            m_shadowLightCount = 0;
            return;  // No lights to cast shadows
        }

        // Determine number of shadow-casting lights (up to MAX_SHADOW_LIGHTS)
        int currentLightCount = std::min(static_cast<int>(lights.size()), MAX_SHADOW_LIGHTS);
        m_shadowLightCount = currentLightCount;

        // Create shadow maps on-demand for existing lights
        for (int i = 0; i < currentLightCount; ++i)
        {
            if (!m_shadowMaps[i] || !m_shadowMaps[i]->IsValid())
            {
                // Clean up invalid shadow map if it exists
                if (m_shadowMaps[i] && !m_shadowMaps[i]->IsValid())
                {
                    m_shadowMaps[i]->Cleanup();
                    m_shadowMaps[i].reset();
                }
                
                // Create new shadow map for this light
                m_shadowMaps[i] = std::make_shared<ShadowMap>();
                if (!m_shadowMaps[i]->Create(m_shadowResolution))
                {
                    std::cerr << "RenderSystem: Failed to create shadow map " << i << "!" << std::endl;
                    m_shadowMaps[i]->Cleanup();
                    m_shadowMaps[i].reset();
                }
            }
        }

        // Clean up shadow maps for lights that no longer exist
        for (int i = currentLightCount; i < MAX_SHADOW_LIGHTS; ++i)
        {
            if (m_shadowMaps[i])
            {
                m_shadowMaps[i]->Cleanup();
                m_shadowMaps[i].reset();
            }
        }

        // Calculate scene center for light direction calculation
        glm::vec3 sceneCenter(0.0f, 0.0f, 0.0f);
        float orthoSize = 20.0f;  // Adjust based on scene size

        // Enable depth testing and disable color writing (shared for all shadow passes)
        glEnable(GL_DEPTH_TEST);
        glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);

        // Render shadow pass for each shadow-casting light
        for (int i = 0; i < m_shadowLightCount; ++i)
        {
            if (!m_shadowMaps[i] || !m_shadowMaps[i]->IsValid())
            {
                continue;
            }

            const auto& shadowLight = lights[i];
            glm::vec3 lightPos = shadowLight.position;
            
            // Calculate light direction (pointing towards scene center)
            glm::vec3 lightDir = glm::normalize(sceneCenter - lightPos);
            
            // Update light space matrix
            m_shadowMaps[i]->UpdateLightSpaceMatrix(lightPos, lightDir, orthoSize, 0.1f, 100.0f);

            // Bind shadow map framebuffer
            m_shadowMaps[i]->Bind();
            
            // Clear depth buffer
            glClear(GL_DEPTH_BUFFER_BIT);

            // Get light space matrices
            glm::mat4 lightView = glm::lookAt(lightPos, lightPos + lightDir, glm::vec3(0.0f, 1.0f, 0.0f));
            glm::mat4 lightProjection = glm::ortho(-orthoSize, orthoSize, -orthoSize, orthoSize, 0.1f, 100.0f);

            // Render all opaque objects to shadow map
            for (auto& gameObject : gameObjects)
            {
                if (!gameObject->IsAlive()) continue;

                auto renderComp = gameObject->GetComponent<RenderComponent>();
                if (!renderComp) continue;

                // Skip transparent objects in shadow pass
                if (renderComp->IsTransparent()) continue;

                // Skip editor-only render components if not in editor mode
                if (renderComp->IsEditorOnly())
                {
                    if (core && !core->IsEditorMode())
                    {
                        continue;
                    }
                }

                DrawEntityShadow(gameObject, m_shadowShader, lightView, lightProjection);
            }
        }

        // Restore color writing
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);

        // Restore render texture framebuffer (it was bound before shadow pass)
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
    }

    void RenderSystem::DrawEntityShadow(GameObjectPtr gameObject, std::shared_ptr<Shader> shadowShader, const glm::mat4& lightView, const glm::mat4& lightProjection)
    {
        auto renderComp = gameObject->GetComponent<RenderComponent>();
        auto transformComp = gameObject->GetComponent<TransformComponent>();

        if (!renderComp || !transformComp) return;

        auto model = renderComp->GetModel();
        if (!model) return;

        try
        {
            // Bind VAO
            GLuint vaoId = model->vao_id();
            glBindVertexArray(vaoId);

            // Calculate model matrix
            glm::mat4 modelMatrix = transformComp->GetModelMatrix();

            // Set shader uniforms for shadow pass
            shadowShader->Use();
            shadowShader->SetUniform("uModel", modelMatrix);
            shadowShader->SetUniform("uView", lightView);
            shadowShader->SetUniform("uProjection", lightProjection);

            // Draw the model (depth only)
            glDrawArrays(GL_TRIANGLES, 0, model->vertex_count());

            // Cleanup
            glBindVertexArray(0);
        }
        catch (const std::exception& e)
        {
            std::cerr << "RenderSystem: Error drawing entity shadow: " << e.what() << std::endl;
            glBindVertexArray(0);
        }
    }

    void RenderSystem::SetShadowEnabled(bool enabled)
    {
        if (m_shadowEnabled == enabled)
        {
            return;  // No change needed
        }

        m_shadowEnabled = enabled;

        if (enabled)
        {
            // Shadow maps will be created on-demand in RenderShadowPass based on current light count
            // This ensures we only create as many shadow maps as there are lights
            // No need to create them all upfront
        }
        else
        {
            // Delete all shadow maps when disabling shadows to free memory
            for (int i = 0; i < MAX_SHADOW_LIGHTS; ++i)
            {
                if (m_shadowMaps[i])
                {
                    m_shadowMaps[i]->Cleanup();
                    m_shadowMaps[i].reset();
                }
            }
            m_shadowLightCount = 0;
            
            // Force OpenGL to process deletions immediately
            glFlush();
        }
    }

    void RenderSystem::SetShadowResolution(int resolution)
    {
        if (resolution <= 0)
        {
            return;
        }

        // Store the resolution setting
        m_shadowResolution = resolution;

        // Only resize existing shadow maps (don't create new ones)
        // Shadow maps should only be created when shadows are enabled
        if (m_shadowEnabled)
        {
            // Only resize shadow maps that actually exist (based on current light count)
            int maxIndex = std::min(m_shadowLightCount, MAX_SHADOW_LIGHTS);
            for (int i = 0; i < maxIndex; ++i)
            {
                if (m_shadowMaps[i] && m_shadowMaps[i]->IsValid())
                {
                    // Only resize if resolution actually changed
                    if (m_shadowMaps[i]->GetResolution() != resolution)
                    {
                        m_shadowMaps[i]->Resize(resolution);
                    }
                }
            }
            
            // Force OpenGL to process any resizes immediately
            glFlush();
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

    void RenderSystem::BeginSceneRender(ScenePtr scene)
    {
        // Get background color from scene if available, otherwise use default
        glm::vec4 backgroundColor(0.2f, 0.2f, 0.3f, 1.0f);
        if (scene)
        {
            backgroundColor = scene->GetBackgroundColor();
        }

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
            
            // Ensure blending is enabled for transparency (state may not persist across context switches)
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            
            // Clear the render texture with scene background color
            Clear(backgroundColor.r, backgroundColor.g, backgroundColor.b, backgroundColor.a);
            
            // Verify we're rendering to the correct framebuffer
            GLint boundFBO = 0;
            glGetIntegerv(GL_FRAMEBUFFER_BINDING, &boundFBO);
        }
        else
        {
            std::cerr << "WARNING: Render texture is invalid, rendering to default framebuffer" << std::endl;
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            glViewport(0, 0, m_width, m_height);
            
            // Ensure blending is enabled for transparency
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            
            Clear(backgroundColor.r, backgroundColor.g, backgroundColor.b, backgroundColor.a);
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