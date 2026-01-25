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

        // Load default shader
        m_defaultShader = ENGINE::ResourceManager::GetInstance().GetShader("Default");
        if (!m_defaultShader)
        {
            std::cerr << "RenderSystem: Warning - Default shader not found in resourceManager" << std::endl;
        }

        m_projectionMatrix = glm::perspective(45.0f, static_cast<float>(width) / static_cast<float>(height), 0.1f, 100.0f);

        // default view matrix
        m_viewMatrix = glm::lookAt(
            glm::vec3(0.0f, 0.0f, 10.0f), // camera position
            glm::vec3(0.0f, 0.0f, 0.0f),  // look at position
            glm::vec3(0.0f, 1.0f, 0.0f)   // up vector
        );

        m_cameraPosition = glm::vec3(0.0f, 0.0f, 10.0f);

        // Create render texture for scene rendering
        m_renderTexture = std::make_shared<RenderTexture>();
        if (!m_renderTexture->Create(width, height))
        {
            std::cerr << "RenderSystem: Failed to create render texture" << std::endl;
        }

        // Shadow maps are created ondemand when shadows are enabled
        for (int i = 0; i < MAX_SHADOW_LIGHTS; ++i)
        {
            m_shadowMaps[i].reset();
        }

        // load shadow shader
        m_shadowShader = ENGINE::ResourceManager::GetInstance().GetShader("ShadowMap");
        if (!m_shadowShader)
        {
            std::cerr << "RenderSystem: Warning : shadowmap shader not found in ResourceManager" << std::endl;
        }
    }

    void RenderSystem::SetActiveCamera(GameObjectPtr camera)
    {
        if (camera && camera->HasComponent<CameraComponent>())
        {
            m_activeCamera = camera;
            m_useManualMatrices = false;
            UpdateCameraMatrices();
        }
        else if (camera == nullptr)
        {
            m_activeCamera = nullptr;
        }
        else
        {
            std::cerr << "RenderSystem: Attempted to set camera gameObject without cameraComponent" << std::endl;
        }
    }

    void RenderSystem::UpdateCameraMatrices()
    {
        if (m_useManualMatrices)
        {
            return; //  not using manual matrices e.g. editor cam
        }
        
        if (m_activeCamera)
        {
            auto cameraComp = m_activeCamera->GetComponent<CameraComponent>();
            if (cameraComp)
            {
                m_viewMatrix = cameraComp->GetViewMatrix();
                m_projectionMatrix = cameraComp->GetProjectionMatrix();
                
                // update camera position for sorting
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
        m_viewMatrix = viewMatrix;
        m_useManualMatrices = true;  
    }

    void RenderSystem::SetProjectionMatrix(const glm::mat4& projectionMatrix)
    {

        m_projectionMatrix = projectionMatrix;
        m_useManualMatrices = true; 
    }

    void RenderSystem::DrawEntities(const std::vector<GameObjectPtr>& gameObjects)
    {
        if (!m_defaultShader)
        {
            std::cerr << "RenderSystem: No default shader" << std::endl;
            return;
        }

        // Find active camera if not set dont auto find cameras if manual matrices are set (editor mode)
        if (!m_activeCamera && !m_useManualMatrices)
        {
            for (auto& gameObject : gameObjects)
            {
                if (gameObject->IsAlive() && gameObject->HasComponent<CameraComponent>())
                {
                    SetActiveCamera(gameObject);
                    break;
                }
            }
        }

        // Update camera matrices from active camera
        // if m_useManualMatrices is true this will skip updating presesrving editor camera matrices
        UpdateCameraMatrices();

        // render shadow pass if shadow mapping is enabled
        if (m_shadowEnabled)
        {
            RenderShadowPass(gameObjects);
        }

        // separate opaque and transparent game objects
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

        // draw opaque game objects first
        for (auto& gameObject : opaqueGameObjects)
        {
            DrawEntity(gameObject);
        }

        // basic soort and draw transparent game objects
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
        
        // dont render editor only objects in game mode, e.g. camera arrow for editor purposes
        if (renderComp->IsEditorOnly())
        {
            auto core = gameObject->GetCore();
            if (core && !core->IsEditorMode())
            {
                return;
            }
        }

        auto model = renderComp->GetModel();
        auto texture = renderComp->GetTexture();
        std::string shaderName = renderComp->GetShaderName();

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
            // Get shader 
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

            // set shader uniforms
            drawShader->Use();
            drawShader->SetUniform("uModel", modelMatrix);
            drawShader->SetUniform("uView", m_viewMatrix);
            drawShader->SetUniform("uProjection", m_projectionMatrix);

            // bind texture
            if (texture)
            {
                texture->SetFilter(renderComp->GetTextureFilter());
                glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_2D, texture->id());
                drawShader->SetUniform("uTexture", 0);
            }

            // set texture tilling uniforms
            bool tilingEnabled = renderComp->IsTextureTilingEnabled();
            glm::vec2 tilingScale = renderComp->GetTextureTilingScale();
            drawShader->SetUniform("uTextureTilingEnabled", tilingEnabled);
            drawShader->SetUniform("uTextureTilingScale", tilingScale);

            // set lighting uniforms for DiffuseSpecular shader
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
                        
                        // light count
                        drawShader->SetUniform("uLightCount", static_cast<int>(lightCount));
                        
                        // set lights, up to 32 for shader limit
                        for (size_t i = 0; i < lightCount && i < 32; ++i)
                        {
                            std::string lightIndex = "uLights[" + std::to_string(i) + "]";
                            drawShader->SetUniform(lightIndex + ".position", lights[i].position);
                            drawShader->SetUniform(lightIndex + ".diffuse", lights[i].diffuse);
                            drawShader->SetUniform(lightIndex + ".specular", lights[i].specular);
                            drawShader->SetUniform(lightIndex + ".intensity", lights[i].intensity);
                            drawShader->SetUniform(lightIndex + ".range", lights[i].range);
                        }

                        // Shadowmapping uniforms if enabled
                        if (m_shadowEnabled && m_shadowLightCount > 0)
                        {
                            // Set number of shadow casting lights
                            drawShader->SetUniform("uShadowLightCount", m_shadowLightCount);
                            
                            // Set light positions and bind cube shadow maps
                            for (int i = 0; i < m_shadowLightCount; ++i)
                            {
                                if (m_shadowMaps[i] && m_shadowMaps[i]->IsValid())
                                {
                                    std::string indexStr = std::to_string(i);
                                    
                                    // Pass light position for cube map sampling
                                    drawShader->SetUniform("uShadowLightPositions[" + indexStr + "]", m_shadowMaps[i]->GetLightPosition());
                                    
                                    // pass far plane for shadow calculation
                                    drawShader->SetUniform("uShadowFarPlanes[" + indexStr + "]", lights[i].range);
                                    
                                    // bind cube shadow map to texture unit
                                    GLuint textureUnit = GL_TEXTURE1 + i;
                                    glActiveTexture(textureUnit);
                                    glBindTexture(GL_TEXTURE_CUBE_MAP, m_shadowMaps[i]->GetDepthTexture());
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

            // entity specific uniforms through ShaderUniformComponent
            if (uniformComp)
            {
                std::string uniformShaderName = uniformComp->GetShaderName();
                if (uniformShaderName.empty() || uniformShaderName == shaderName)
                {
                    drawShader->Use();
                    uniformComp->ApplyUniforms(drawShader);
                }
            }

            // handle backface culling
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
            
            // Check for opengl errors after draw
            GLenum error = glGetError();
            if (error != GL_NO_ERROR)
            {
                std::cerr << "RenderSystem: OpenGL error after glDrawArrays" << std::endl;
            }

            // Cleanup
            glBindVertexArray(0);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, 0);
            // Unbind shadow map textures (only unbind used ones)
            for (int i = 0; i < m_shadowLightCount && i < MAX_SHADOW_LIGHTS; ++i)
            {
                glActiveTexture(GL_TEXTURE1 + i);
                if (m_shadowMaps[i] && m_shadowMaps[i]->IsValid() && m_shadowMaps[i]->IsCubeMap())
                {
                    glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
                }
                else
                {
                    glBindTexture(GL_TEXTURE_2D, 0);
                }
            }
        }
        catch (const std::exception& e)
        {
            std::cerr << "RenderSystem: Error drawing entity: " << e.what() << std::endl;
            glBindVertexArray(0);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, 0);
            for (int i = 0; i < m_shadowLightCount && i < MAX_SHADOW_LIGHTS; ++i)
            {
                glActiveTexture(GL_TEXTURE1 + i);
                if (m_shadowMaps[i] && m_shadowMaps[i]->IsValid() && m_shadowMaps[i]->IsCubeMap())
                {
                    glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
                }
                else
                {
                    glBindTexture(GL_TEXTURE_2D, 0);
                }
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
            // clean up all shadow maps if no lights exist
            for (int i = 0; i < MAX_SHADOW_LIGHTS; ++i)
            {
                if (m_shadowMaps[i])
                {
                    m_shadowMaps[i]->Cleanup();
                    m_shadowMaps[i].reset();
                }
            }
            m_shadowLightCount = 0;
            return;  // no lights to cast shadows
        }

        // determiine number of shadow casting lights 
        int currentLightCount = std::min(static_cast<int>(lights.size()), MAX_SHADOW_LIGHTS);
        m_shadowLightCount = currentLightCount;

        //  shadow maps on-demand for existing lights
        for (int i = 0; i < currentLightCount; ++i)
        {
            if (!m_shadowMaps[i] || !m_shadowMaps[i]->IsValid())
            {
                // invalid shadow map
                if (m_shadowMaps[i] && !m_shadowMaps[i]->IsValid())
                {
                    m_shadowMaps[i]->Cleanup();
                    m_shadowMaps[i].reset();
                }
                
                // create new cube shadow map for point light
                m_shadowMaps[i] = std::make_shared<ShadowMap>();
                if (!m_shadowMaps[i]->CreateCube(m_shadowResolution))
                {
                    std::cerr << "RenderSystem: Failed to create cube shadow map" << std::endl;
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

        // Enable depth testing and disable color writing
        glEnable(GL_DEPTH_TEST);
        glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);

        // render shadow pass for each light
        for (int i = 0; i < m_shadowLightCount; ++i)
        {
            if (!m_shadowMaps[i] || !m_shadowMaps[i]->IsValid())
            {
                continue;
            }

            const auto& shadowLight = lights[i];
            glm::vec3 lightPos = shadowLight.position;
            
            // Update cube shadow map matrices for this point light
            // use light range as far plane
            float farPlane = std::max(shadowLight.range, 10.0f);
            m_shadowMaps[i]->UpdateCubeMatrices(lightPos, farPlane);

            // Render each face of the cube shadow map
            for (int face = 0; face < 6; ++face)
            {
                m_shadowMaps[i]->BindCubeFace(face);
                
                glClear(GL_DEPTH_BUFFER_BIT);

                // get view and projection matrices for this face
                const glm::mat4& lightSpaceMatrix = m_shadowMaps[i]->GetCubeFaceMatrix(face);
                
                // cube map = lightSpaceMatrix = projection * view
                glm::mat4 lightView = glm::mat4(1.0f);
                glm::mat4 lightProjection = glm::mat4(1.0f);
                
                float aspect = 1.0f;
                lightProjection = glm::perspective(glm::radians(90.0f), aspect, 0.1f, farPlane);
                
                // calculate view matrix for this face
                glm::vec3 directions[6] = {
                    glm::vec3(1.0f, 0.0f, 0.0f),
                    glm::vec3(-1.0f, 0.0f, 0.0f),
                    glm::vec3(0.0f, 1.0f, 0.0f),  
                    glm::vec3(0.0f, -1.0f, 0.0f),
                    glm::vec3(0.0f, 0.0f, 1.0f),  
                    glm::vec3(0.0f, 0.0f, -1.0f)  
                };
                
                glm::vec3 ups[6] = {
                    glm::vec3(0.0f, -1.0f, 0.0f),
                    glm::vec3(0.0f, -1.0f, 0.0f), 
                    glm::vec3(0.0f, 0.0f, 1.0f),  
                    glm::vec3(0.0f, 0.0f, -1.0f),  
                    glm::vec3(0.0f, -1.0f, 0.0f),  
                    glm::vec3(0.0f, -1.0f, 0.0f)  
                };
                
                glm::vec3 target = lightPos + directions[face];
                lightView = glm::lookAt(lightPos, target, ups[face]);

                // shader uniforms for this light
                m_shadowShader->Use();
                m_shadowShader->SetUniform("uLightPos", lightPos);
                m_shadowShader->SetUniform("uFarPlane", farPlane);

                // Render all opaque objects to this cube face
                for (auto& gameObject : gameObjects)
                {
                    if (!gameObject->IsAlive()) continue;

                    auto renderComp = gameObject->GetComponent<RenderComponent>();
                    if (!renderComp) continue;

                    // skip transparent objects
                    if (renderComp->IsTransparent()) continue;

                    // skip editor only render components if not in editor mode
                    if (renderComp->IsEditorOnly())
                    {
                        if (core && !core->IsEditorMode())
                        {
                            continue;
                        }
                    }
                    // to render use the combined matrices (lightView and lightProjection)
                    DrawEntityShadow(gameObject, m_shadowShader, lightView, lightProjection);
                }
            }
        }

        // return to color writing after shadow pass
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);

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
            GLuint vaoId = model->vao_id();
            glBindVertexArray(vaoId);

            glm::mat4 modelMatrix = transformComp->GetModelMatrix();

            shadowShader->Use();
            shadowShader->SetUniform("uModel", modelMatrix);
            shadowShader->SetUniform("uView", lightView);
            shadowShader->SetUniform("uProjection", lightProjection);

            // bind texture if available for alpha testing so transparant texture doesnt cast shadows
            auto texture = renderComp->GetTexture();
            if (texture)
            {
                texture->SetFilter(renderComp->GetTextureFilter());
                glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_2D, texture->id());
                shadowShader->SetUniform("uTexture", 0);
                shadowShader->SetUniform("uHasTexture", true);
                
                // Set texture tiling uniforms
                bool tilingEnabled = renderComp->IsTextureTilingEnabled();
                glm::vec2 tilingScale = renderComp->GetTextureTilingScale();
                shadowShader->SetUniform("uTextureTilingEnabled", tilingEnabled);
                shadowShader->SetUniform("uTextureTilingScale", tilingScale);
            }
            else
            {
                shadowShader->SetUniform("uHasTexture", false);
            }
            
            // set alpha transparancy threshold
            shadowShader->SetUniform("uAlphaThreshold", 0.5f);

            // Draw the model depth only
            glDrawArrays(GL_TRIANGLES, 0, model->vertex_count());

            // Cleanup
            glBindVertexArray(0);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, 0);
        }
        catch (const std::exception& e)
        {
            std::cerr << "RenderSystem: Error drawing entity shadow: " << e.what() << std::endl;
            glBindVertexArray(0);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, 0);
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
            // Shadow maps will be created on demand in renderShadowPass
        }
        else
        {
            // delete all shadow maps when disabling shadows to free memory
            for (int i = 0; i < MAX_SHADOW_LIGHTS; ++i)
            {
                if (m_shadowMaps[i])
                {
                    m_shadowMaps[i]->Cleanup();
                    m_shadowMaps[i].reset();
                }
            }
            m_shadowLightCount = 0;
            
            // force Openl to process deletions immdiately
            glFlush();
        }
    }

    void RenderSystem::SetShadowResolution(int resolution)
    {
        if (resolution <= 0)
        {
            return;
        }

        m_shadowResolution = resolution;

        // resizie exiting shadow maps without creating new ones
        if (m_shadowEnabled)
        {
            int maxIndex = std::min(m_shadowLightCount, MAX_SHADOW_LIGHTS);
            for (int i = 0; i < maxIndex; ++i)
            {
                if (m_shadowMaps[i] && m_shadowMaps[i]->IsValid())
                {
                    if (m_shadowMaps[i]->GetResolution() != resolution)
                    {
                        m_shadowMaps[i]->Resize(resolution);
                    }
                }
            }
            
            glFlush();
        }
    }

    void RenderSystem::SortTransparentEntities(std::vector<GameObjectPtr>& gameObjects)
    {
        // sort transparant object farthest to nearest for basic transparacny rendering
        std::sort(gameObjects.begin(), gameObjects.end(), [this](const GameObjectPtr& a, const GameObjectPtr& b) 
            {
                auto transformA = a->GetComponent<TransformComponent>();
                auto transformB = b->GetComponent<TransformComponent>();

                if (!transformA || !transformB) return false;

                float distA = glm::distance(transformA->GetPosition(), m_cameraPosition);
                float distB = glm::distance(transformB->GetPosition(), m_cameraPosition);

                return distA > distB; 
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
        glm::vec4 backgroundColor(0.2f, 0.2f, 0.3f, 1.0f); // default
        if (scene)
        {
            backgroundColor = scene->GetBackgroundColor();
        }

        if (m_renderTexture && m_renderTexture->IsValid())
        {
            m_renderTexture->Bind();
            
            GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
            if (status != GL_FRAMEBUFFER_COMPLETE)
            {
                std::cerr << "ERROR: Render texture framebuffer not complete" << std::endl;
            }
            
            glViewport(0, 0, m_renderTexture->GetWidth(), m_renderTexture->GetHeight());
            
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            
            // clea using background color
            Clear(backgroundColor.r, backgroundColor.g, backgroundColor.b, backgroundColor.a);
            
            GLint boundFBO = 0;
            glGetIntegerv(GL_FRAMEBUFFER_BINDING, &boundFBO);
        }
        else
        {
            std::cerr << "WARNING: Render texture is invalid, rendering to default framebuffer" << std::endl;
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            glViewport(0, 0, m_width, m_height);
            
            // blending for transparancy
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            
            Clear(backgroundColor.r, backgroundColor.g, backgroundColor.b, backgroundColor.a);
        }
    }

    void RenderSystem::EndSceneRender()
    {
        if (m_renderTexture && m_renderTexture->IsValid())
        {
            GLint boundFBO = 0;
            glGetIntegerv(GL_FRAMEBUFFER_BINDING, &boundFBO);
            GLuint expectedFBO = m_renderTexture->GetFBO();
            
            if (boundFBO != expectedFBO)
            {
                std::cerr << "WARNING: FBO mismatch before unbind" << std::endl;
            }
            
            glFlush();
            
            m_renderTexture->Unbind();
        }
        else
        {
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
        }

        // restore viewport in case of change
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

        // update projection matrix will be overridden by active camera if set
        if (height > 0)
        {
            m_projectionMatrix = glm::perspective(45.0f, static_cast<float>(width) / static_cast<float>(height), 0.1f, 100.0f);
        }
        
        // Update active camera aspect ratio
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