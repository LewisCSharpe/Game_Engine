#include "PostProcessingSystem.h"
#include "ResourceManager.h"
#include <iostream>

namespace ENGINE
{
    PostProcessingSystem::PostProcessingSystem()
        : m_width(0)
        , m_height(0)
        , m_enabled(false)
        , m_initialized(false)
    {
        // default parameters 
        m_shaderParameters["blurPasses"] = 10.0f;  
        m_shaderParameters["blurDistance"] = 2.5f; 
        m_shaderParameters["gamma"] = 1.0f;  
    }

    PostProcessingSystem::~PostProcessingSystem()
    {
        Cleanup();
    }

    void PostProcessingSystem::Initialize(int width, int height)
    {
        if (m_initialized)
        {
            Resize(width, height);
            return;
        }

        m_width = width;
        m_height = height;

        m_fullscreenQuad.Initialize();

        auto& resourceManager = ResourceManager::GetInstance();
        m_blurShader = resourceManager.GetShader("Blur");
        if (!m_blurShader)
        {
            std::cerr << "PostProcessingSystem: blur shader not found" << std::endl;
        }

        // only create bloom textures if needd
        if (NeedsBloomTextures())
        {
            CreateBloomTextures();
        }

        m_initialized = true;
        std::cout << "PostProcessingSystem: Initialized successfully (" << width << "x" << height << ")" << std::endl;
    }

    void PostProcessingSystem::SetPostProcessingShader(const std::string& shaderName)
    {
        bool previousNeededBloom = NeedsBloomTextures();

        if (shaderName.empty())
        {
            m_selectedShader.reset();
            m_selectedShaderName.clear();
            m_enabled = false;
            
            // dstroy bloom textures if theyre no longer needed
            if (previousNeededBloom && !NeedsBloomTextures())
            {
                DestroyBloomTextures();
            }
            return;
        }

        auto& resourceManager = ResourceManager::GetInstance();
        
        // check its a post-processing shader
        if (!resourceManager.IsPostProcessingShader(shaderName))
        {
            std::cerr << "PostProcessingSystem: Shader '" << shaderName << "' is not a post-processing shader" << std::endl;
            return;
        }

        auto shader = resourceManager.GetShader(shaderName);
        if (!shader)
        {
            std::cerr << "PostProcessingSystem: Failed to load shader: " << shaderName << std::endl;
            return;
        }

        m_selectedShader = shader;
        m_selectedShaderName = shaderName;
        m_enabled = true;
        
        // check if we need to create or destroy bloom textures
        bool nowNeedsBloom = NeedsBloomTextures();
        if (nowNeedsBloom && !previousNeededBloom)
        {
            if (m_initialized)
            {
                CreateBloomTextures();
            }
        }
        else if (!nowNeedsBloom && previousNeededBloom)
        {
            DestroyBloomTextures();
        }
        
        std::cout << "PostProcessingSystem: Selected shader: " << shaderName << std::endl;
    }

    void PostProcessingSystem::Resize(int width, int height)
    {
        if (width <= 0 || height <= 0)
        {
            return;
        }

        if (m_initialized && m_width == width && m_height == height)
        {
            return;  // no need to resize
        }

        m_width = width;
        m_height = height;

        if (m_bloomPingPongTextures[0])
        {
            m_bloomPingPongTextures[0]->Resize(width, height);
        }
        if (m_bloomPingPongTextures[1])
        {
            m_bloomPingPongTextures[1]->Resize(width, height);
        }
    }

    void PostProcessingSystem::ApplyBloom(std::shared_ptr<Texture> inputTexture, std::shared_ptr<RenderTexture> outputRenderTexture)
    {
        int outputWidth = m_width;
        int outputHeight = m_height;
        if (outputRenderTexture && outputRenderTexture->IsValid())
        {
            outputWidth = outputRenderTexture->GetWidth();
            outputHeight = outputRenderTexture->GetHeight();
        }

        if (!m_enabled || !m_selectedShader)
        {
            // post-processing disabled render the input texture directly
            if (outputRenderTexture && outputRenderTexture->IsValid())
            {
                outputRenderTexture->Bind();
            }
            else
            {
                glBindFramebuffer(GL_FRAMEBUFFER, 0);
            }
            glViewport(0, 0, outputWidth, outputHeight);
            
            // PostProcessing shader as fallback
            auto& resourceManager = ResourceManager::GetInstance();
            auto fallbackShader = resourceManager.GetShader("PostProcessing");
            if (fallbackShader && inputTexture)
            {
                GLuint textureId = inputTexture->id();
                if (textureId == 0)
                {
                    std::cerr << "PostProcessingSystem: Input texture ID is 0" << std::endl;
                    return;
                }
                
                // Ensure fullscreen quad is initialized
                if (!m_fullscreenQuad.IsInitialized())
                {
                    std::cout << "PostProcessingSystem: FullscreenQuad not initialized, initializing now" << std::endl;
                    m_fullscreenQuad.Initialize();
                }
                
                // clear any previous OpenGL errors
                while (glGetError() != GL_NO_ERROR) {}
                
                glDisable(GL_DEPTH_TEST);
                
                fallbackShader->Use();

                GLuint programId = fallbackShader->getProgramId();
                if (programId == 0)
                {
                    std::cerr << "PostProcessingSystem: Shader not have compiled correctly" << std::endl;
                    glEnable(GL_DEPTH_TEST);
                    return;
                }
                
                GLenum error = glGetError();
                if (error != GL_NO_ERROR)
                {
                    std::cerr << "PostProcessingSystem: OpenGL error after shader use()" << std::endl;
                    glEnable(GL_DEPTH_TEST);
                    return;
                }
                
                glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_2D, textureId);
                
                error = glGetError();
                if (error != GL_NO_ERROR)
                {
                    std::cerr << "PostProcessingSystem: OpenGL error after texture bind" << std::endl;
                    glEnable(GL_DEPTH_TEST);
                    return;
                }
                
                fallbackShader->SetUniform("uScreenTexture", 0);
                error = glGetError();
                if (error != GL_NO_ERROR)
                {
                    std::cerr << "PostProcessingSystem: OpenGL error after uniform set" << std::endl;
                    glEnable(GL_DEPTH_TEST);
                    return;
                }
                
                m_fullscreenQuad.Render();
                error = glGetError();
                if (error != GL_NO_ERROR)
                {
                    std::cerr << "PostProcessingSystem: OpenGL error after FullscreenQuad render" << std::endl;
                }
                
                // cleanup
                glBindTexture(GL_TEXTURE_2D, 0);
                glEnable(GL_DEPTH_TEST);
            }
            return;
        }

        if (!m_initialized || !inputTexture || !m_selectedShader)
        {
            std::cerr << "PostProcessingSystem: Cannot apply post-processing  system not properly initialized or no shader selected" << std::endl;
            return;
        }

        // Check bloom shader (needs blur passes)
        bool isBloomShader = (m_selectedShaderName == "Bloom");
        bool isBlurShader = (m_selectedShaderName == "Blur");

        if (isBloomShader && m_blurShader)
        {      
            // Blur the input texture (ping-pong blur)
            int blurPasses = static_cast<int>(GetParameter("blurPasses"));
            blurPasses = std::max(1, std::min(blurPasses, 50));
            int blurredTextureIndex = BlurTexture(inputTexture, blurPasses);

            // combine original scene with blurred bloom
            if (outputRenderTexture && outputRenderTexture->IsValid())
            {
                outputRenderTexture->Bind();
            }
            else
            {
                glBindFramebuffer(GL_FRAMEBUFFER, 0);
            }
            glViewport(0, 0, outputWidth, outputHeight);

            glDisable(GL_DEPTH_TEST);
            m_selectedShader->Use();
            
            // Bind texture
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, inputTexture->id());
            m_selectedShader->SetUniform("uScene", 0);

            // Bind blurred bloom texture (use the texture containing the final blurred result)
            glActiveTexture(GL_TEXTURE1);
            if (blurredTextureIndex >= 0 && blurredTextureIndex < 2)
            {
                glBindTexture(GL_TEXTURE_2D, m_bloomPingPongTextures[blurredTextureIndex]->GetColorTexture()->id());
            }
            m_selectedShader->SetUniform("uBloomBlur", 1);

            // apply shader parameters
            m_selectedShader->SetUniform("uGamma", GetParameter("gamma"));

            m_fullscreenQuad.Render();

            glBindTexture(GL_TEXTURE_2D, 0);
            glEnable(GL_DEPTH_TEST);
        }
        else if (isBlurShader && m_blurShader)
        {
            // For blur shader apply blur passes with ping-pong
            int blurPasses = static_cast<int>(GetParameter("blurPasses"));
            blurPasses = std::max(1, std::min(blurPasses, 50));
            int blurredTextureIndex = BlurTexture(inputTexture, blurPasses);

            if (outputRenderTexture && outputRenderTexture->IsValid())
            {
                outputRenderTexture->Bind();
            }
            else
            {
                glBindFramebuffer(GL_FRAMEBUFFER, 0);
            }
            glViewport(0, 0, outputWidth, outputHeight);

            glDisable(GL_DEPTH_TEST);
            
            // just render blurred texture
            auto& resourceManager = ResourceManager::GetInstance();
            auto postProcessingShader = resourceManager.GetShader("PostProcessing");
            if (postProcessingShader)
            {
                postProcessingShader->Use();
                glActiveTexture(GL_TEXTURE0);
                if (blurredTextureIndex >= 0 && blurredTextureIndex < 2)
                {
                    glBindTexture(GL_TEXTURE_2D, m_bloomPingPongTextures[blurredTextureIndex]->GetColorTexture()->id());
                }
                else
                {
                    glBindTexture(GL_TEXTURE_2D, inputTexture->id());
                }
                postProcessingShader->SetUniform("uScreenTexture", 0);
                m_fullscreenQuad.Render();
            }

            glBindTexture(GL_TEXTURE_2D, 0);
            glEnable(GL_DEPTH_TEST);
        }
        else
        {
            // for other shaders apply the selectd shader directly
            if (outputRenderTexture && outputRenderTexture->IsValid())
            {
                outputRenderTexture->Bind();
            }
            else
            {
                glBindFramebuffer(GL_FRAMEBUFFER, 0);
            }
            glViewport(0, 0, outputWidth, outputHeight);

            glDisable(GL_DEPTH_TEST);
            m_selectedShader->Use();
            
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, inputTexture->id());
            m_selectedShader->SetUniform("uScreenTexture", 0);

            for (const auto& param : m_shaderParameters)
            {
                m_selectedShader->SetUniform(param.first, param.second);
            }

            m_fullscreenQuad.Render();

            glBindTexture(GL_TEXTURE_2D, 0);
            glEnable(GL_DEPTH_TEST);
        }
    }

    int PostProcessingSystem::BlurTexture(std::shared_ptr<Texture> input, int blurPasses)
    {
        if (!m_blurShader)
        {
            return -1;
        }
        
        // create bloom textures if they dont exist
        if (!m_bloomPingPongTextures[0] || !m_bloomPingPongTextures[1])
        {
            CreateBloomTextures();
            if (!m_bloomPingPongTextures[0] || !m_bloomPingPongTextures[1])
            {
                return -1;
            }
        }

        bool horizontal = true;
        
        m_blurShader->Use();
        glActiveTexture(GL_TEXTURE0);
        glDisable(GL_DEPTH_TEST);

        for (int i = 0; i < blurPasses; i++)
        {
            auto& targetTexture = horizontal ? m_bloomPingPongTextures[0] : m_bloomPingPongTextures[1];
            targetTexture->Bind();
            glViewport(0, 0, m_width, m_height);

            if (i == 0)
            {
                glBindTexture(GL_TEXTURE_2D, input->id());
            }
            else
            {
                auto& sourceTexture = horizontal ? m_bloomPingPongTextures[1] : m_bloomPingPongTextures[0];
                glBindTexture(GL_TEXTURE_2D, sourceTexture->GetColorTexture()->id());
            }
            
            // wrapping mode to CLAMP_TO_EDGE to prevent edge bleeding
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

            m_blurShader->SetUniform("image", 0);
            m_blurShader->SetUniform("horizontal", horizontal);
            m_blurShader->SetUniform("uBlurDistance", GetParameter("blurDistance"));

            m_fullscreenQuad.Render();

            horizontal = !horizontal;
        }

        // Unbind
        glBindTexture(GL_TEXTURE_2D, 0);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glEnable(GL_DEPTH_TEST);

        // return index of texture containing final blurred result, if even [1], if odd [0]
        return (blurPasses % 2 == 0) ? 1 : 0;
    }

    void PostProcessingSystem::RenderFullscreenQuad(std::shared_ptr<Shader> shader, std::shared_ptr<Texture> texture, int textureUnit)
    {
        if (!shader || !texture)
        {
            return;
        }

        glDisable(GL_DEPTH_TEST);

        shader->Use();
        glActiveTexture(GL_TEXTURE0 + textureUnit);
        glBindTexture(GL_TEXTURE_2D, texture->id());
        shader->SetUniform("uScreenTexture", textureUnit);

        m_fullscreenQuad.Render();

        glBindTexture(GL_TEXTURE_2D, 0);
        glEnable(GL_DEPTH_TEST);
    }

    void PostProcessingSystem::ReinitializeFullscreenQuad()
    {
        m_fullscreenQuad.Cleanup();
        m_fullscreenQuad.Initialize();
        std::cout << "PostProcessingSystem: FullscreenQuad reinitialized for new context" << std::endl;
    }

    void PostProcessingSystem::SetEnabled(bool enabled)
    {
        bool previousNeededBloom = NeedsBloomTextures();
        m_enabled = enabled;
        bool nowNeedsBloom = NeedsBloomTextures();
        
        if (nowNeedsBloom && !previousNeededBloom)
        {
            // need to create bloom textures
            if (m_initialized)
            {
                CreateBloomTextures();
            }
        }
        else if (!nowNeedsBloom && previousNeededBloom)
        {
            DestroyBloomTextures();
        }
    }

    void PostProcessingSystem::Cleanup()
    {
        DestroyBloomTextures();
        m_fullscreenQuad.Cleanup();
        m_initialized = false;
    }

    bool PostProcessingSystem::NeedsBloomTextures() const
    {
        return m_enabled && (m_selectedShaderName == "Bloom" || m_selectedShaderName == "Blur");
    }

    void PostProcessingSystem::CreateBloomTextures()
    {
        // only create if they dont already exist
        if (m_bloomPingPongTextures[0] && m_bloomPingPongTextures[1])
        {
            // resizie if needed
            if (m_bloomPingPongTextures[0]->GetWidth() != m_width || m_bloomPingPongTextures[0]->GetHeight() != m_height)
            {
                m_bloomPingPongTextures[0]->Resize(m_width, m_height);
                m_bloomPingPongTextures[1]->Resize(m_width, m_height);
            }
            return;
        }

        m_bloomPingPongTextures[0] = std::make_shared<RenderTexture>();
        if (!m_bloomPingPongTextures[0]->Create(m_width, m_height))
        {
            std::cerr << "PostProcessingSystem: Failed to create bloom ping-pong texture 0" << std::endl;
            m_bloomPingPongTextures[0].reset();
            return;
        }

        m_bloomPingPongTextures[1] = std::make_shared<RenderTexture>();
        if (!m_bloomPingPongTextures[1]->Create(m_width, m_height))
        {
            std::cerr << "PostProcessingSystem: Failed to create bloom ping-pong texture 1" << std::endl;
            m_bloomPingPongTextures[1].reset();
            // cleanup the first one if second failed
            if (m_bloomPingPongTextures[0])
            {
                m_bloomPingPongTextures[0]->Cleanup();
                m_bloomPingPongTextures[0].reset();
            }
            return;
        }

        std::cout << "PostProcessingSystem: Created bloom ping pong textures (" << m_width << "x" << m_height << ")" << std::endl;
    }

    void PostProcessingSystem::DestroyBloomTextures()
    {
        if (m_bloomPingPongTextures[0])
        {
            m_bloomPingPongTextures[0]->Cleanup();
            m_bloomPingPongTextures[0].reset();
        }
        if (m_bloomPingPongTextures[1])
        {
            m_bloomPingPongTextures[1]->Cleanup();
            m_bloomPingPongTextures[1].reset();
        }

        if (m_bloomExtractTexture)
        {
            m_bloomExtractTexture->Cleanup();
            m_bloomExtractTexture.reset();
        }
        
        std::cout << "PostProcessingSystem: Destroyed bloom textures" << std::endl;
    }
}
