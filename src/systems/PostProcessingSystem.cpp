#include "PostProcessingSystem.h"
#include "ResourceManager.h"
#include <iostream>

namespace ENGINE
{
    PostProcessingSystem::PostProcessingSystem()
        : m_width(0)
        , m_height(0)
        , m_bloomThreshold(1.0f)
        , m_gamma(2.2f)
        , m_bloomIntensity(1.0f)
        , m_enabled(true)
        , m_initialized(false)
    {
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

        // Initialize fullscreen quad
        m_fullscreenQuad.Initialize();

        // Load shaders
        auto& resourceManager = ResourceManager::GetInstance();
        m_postProcessingShader = resourceManager.GetShader("PostProcessing");
        m_bloomShader = resourceManager.GetShader("Bloom");
        m_blurShader = resourceManager.GetShader("Blur");

        bool allShadersLoaded = true;

        if (!m_postProcessingShader)
        {
            std::cerr << "PostProcessingSystem: PostProcessing shader not found!" << std::endl;
            allShadersLoaded = false;
        }
        if (!m_bloomShader)
        {
            std::cerr << "PostProcessingSystem: Bloom shader not found! Make sure Bloom-VS.vs and Bloom-FS.fs exist." << std::endl;
            allShadersLoaded = false;
        }
        if (!m_blurShader)
        {
            std::cerr << "PostProcessingSystem: Blur shader not found! Make sure Blur-VS.vs and Blur-FS.fs exist." << std::endl;
            allShadersLoaded = false;
        }

        if (!allShadersLoaded)
        {
            std::cerr << "PostProcessingSystem: Initialization failed - required shaders not loaded!" << std::endl;
            m_initialized = false;
            return;
        }

        // Create render textures for bloom
        m_bloomExtractTexture = std::make_shared<RenderTexture>();
        if (!m_bloomExtractTexture->Create(width, height))
        {
            std::cerr << "PostProcessingSystem: Failed to create bloom extract texture!" << std::endl;
            m_initialized = false;
            return;
        }

        m_bloomPingPongTextures[0] = std::make_shared<RenderTexture>();
        if (!m_bloomPingPongTextures[0]->Create(width, height))
        {
            std::cerr << "PostProcessingSystem: Failed to create bloom ping-pong texture 0!" << std::endl;
            m_initialized = false;
            return;
        }

        m_bloomPingPongTextures[1] = std::make_shared<RenderTexture>();
        if (!m_bloomPingPongTextures[1]->Create(width, height))
        {
            std::cerr << "PostProcessingSystem: Failed to create bloom ping-pong texture 1!" << std::endl;
            m_initialized = false;
            return;
        }

        m_initialized = true;
        std::cout << "PostProcessingSystem: Initialized successfully (" << width << "x" << height << ")" << std::endl;
    }

    void PostProcessingSystem::Resize(int width, int height)
    {
        if (width <= 0 || height <= 0)
        {
            return;
        }

        m_width = width;
        m_height = height;

        if (m_bloomExtractTexture)
        {
            m_bloomExtractTexture->Resize(width, height);
        }
        if (m_bloomPingPongTextures[0])
        {
            m_bloomPingPongTextures[0]->Resize(width, height);
        }
        if (m_bloomPingPongTextures[1])
        {
            m_bloomPingPongTextures[1]->Resize(width, height);
        }
    }

    void PostProcessingSystem::ApplyBloom(std::shared_ptr<Texture> inputTexture, std::shared_ptr<Texture> outputTexture)
    {
        if (!m_enabled)
        {
            // Post-processing disabled, just render the input texture directly
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            glViewport(0, 0, m_width, m_height);
            
            if (m_postProcessingShader && inputTexture)
            {
                glDisable(GL_DEPTH_TEST);
                m_postProcessingShader->Use();
                glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_2D, inputTexture->id());
                m_postProcessingShader->SetUniform("uScreenTexture", 0);
                
                m_fullscreenQuad.Render();
                
                glBindTexture(GL_TEXTURE_2D, 0);
                glEnable(GL_DEPTH_TEST);
            }
            return;
        }

        if (!m_initialized || !inputTexture || !m_blurShader || !m_bloomShader)
        {
            std::cerr << "PostProcessingSystem: Cannot apply bloom - system not properly initialized" << std::endl;
            return;
        }

        // Step 1: Extract bright areas
        // For simplicity, we'll use the input texture directly as the bloom source
        // In a full implementation, you'd render to m_bloomExtractTexture with a threshold shader
        
        // Step 2: Blur the input texture (ping-pong blur)
        // This simulates bloom by blurring bright areas
        int blurredTextureIndex = BlurTexture(inputTexture, 10);

        // Step 3: Combine original scene with blurred bloom
        // Render to default framebuffer
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(0, 0, m_width, m_height);

        glDisable(GL_DEPTH_TEST);
        m_bloomShader->Use();
        
        // Bind scene texture
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, inputTexture->id());
        m_bloomShader->SetUniform("uScene", 0);

        // Bind blurred bloom texture (use the texture containing the final blurred result)
        glActiveTexture(GL_TEXTURE1);
        if (blurredTextureIndex >= 0 && blurredTextureIndex < 2)
        {
            glBindTexture(GL_TEXTURE_2D, m_bloomPingPongTextures[blurredTextureIndex]->GetColorTexture()->id());
        }
        m_bloomShader->SetUniform("uBloomBlur", 1);

        m_bloomShader->SetUniform("uGamma", m_gamma);
        // Note: If your Bloom shader supports intensity, you can add: m_bloomShader->SetUniform("uBloomIntensity", m_bloomIntensity);

        m_fullscreenQuad.Render();

        glBindTexture(GL_TEXTURE_2D, 0);
        glEnable(GL_DEPTH_TEST);
    }

    int PostProcessingSystem::BlurTexture(std::shared_ptr<Texture> input, int blurPasses)
    {
        if (!m_blurShader || !m_bloomPingPongTextures[0] || !m_bloomPingPongTextures[1])
        {
            return -1;
        }

        bool horizontal = true;
        
        m_blurShader->Use();
        glActiveTexture(GL_TEXTURE0);
        glDisable(GL_DEPTH_TEST);

        for (int i = 0; i < blurPasses; i++)
        {
            // Bind the appropriate render texture
            auto& targetTexture = horizontal ? m_bloomPingPongTextures[0] : m_bloomPingPongTextures[1];
            targetTexture->Bind();
            glViewport(0, 0, m_width, m_height);

            // Bind source texture
            if (i == 0)
            {
                glBindTexture(GL_TEXTURE_2D, input->id());
            }
            else
            {
                auto& sourceTexture = horizontal ? m_bloomPingPongTextures[1] : m_bloomPingPongTextures[0];
                glBindTexture(GL_TEXTURE_2D, sourceTexture->GetColorTexture()->id());
            }

            m_blurShader->SetUniform("image", 0);
            m_blurShader->SetUniform("horizontal", horizontal);

            m_fullscreenQuad.Render();

            horizontal = !horizontal;
        }

        // Unbind
        glBindTexture(GL_TEXTURE_2D, 0);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glEnable(GL_DEPTH_TEST);

        // Return index of texture containing final blurred result
        // After blurPasses, if horizontal started as true and we do even passes, result is in [1]
        // If odd passes, result is in [0]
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

    void PostProcessingSystem::Cleanup()
    {
        m_bloomExtractTexture.reset();
        m_bloomPingPongTextures[0].reset();
        m_bloomPingPongTextures[1].reset();

        m_initialized = false;
    }
}
