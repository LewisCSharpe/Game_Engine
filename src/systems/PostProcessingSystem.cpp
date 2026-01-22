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
        // Initialize default parameters for common shaders
        // Bloom shader parameters
        m_shaderParameters["blurPasses"] = 10.0f;  // Number of blur passes for bloom
        m_shaderParameters["blurDistance"] = 2.5f;  // Blur distance (tex_offset multiplier)
        m_shaderParameters["gamma"] = 1.0f;  // Gamma correction for bloom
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

        // Load Blur shader (needed for bloom effects)
        auto& resourceManager = ResourceManager::GetInstance();
        m_blurShader = resourceManager.GetShader("Blur");
        if (!m_blurShader)
        {
            std::cerr << "PostProcessingSystem: Blur shader not found! Make sure Blur-VS.vs and Blur-FS.fs exist." << std::endl;
        }

        // Only create bloom textures if they're needed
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
            
            // Destroy bloom textures if they're no longer needed
            if (previousNeededBloom && !NeedsBloomTextures())
            {
                DestroyBloomTextures();
            }
            return;
        }

        auto& resourceManager = ResourceManager::GetInstance();
        
        // Validate that it's a post-processing shader
        if (!resourceManager.IsPostProcessingShader(shaderName))
        {
            std::cerr << "PostProcessingSystem: Shader '" << shaderName << "' is not a post-processing shader!" << std::endl;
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
        m_enabled = true;  // Auto-enable when shader is selected
        
        // Check if we need to create or destroy bloom textures
        bool nowNeedsBloom = NeedsBloomTextures();
        if (nowNeedsBloom && !previousNeededBloom)
        {
            // Need to create bloom textures
            if (m_initialized)
            {
                CreateBloomTextures();
            }
        }
        else if (!nowNeedsBloom && previousNeededBloom)
        {
            // No longer need bloom textures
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

        // Only resize if dimensions actually changed
        if (m_initialized && m_width == width && m_height == height)
        {
            return;  // Already correct size, no need to resize
        }

        m_width = width;
        m_height = height;

        // Only resize bloom textures if they exist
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
        // Determine output dimensions
        int outputWidth = m_width;
        int outputHeight = m_height;
        if (outputRenderTexture && outputRenderTexture->IsValid())
        {
            outputWidth = outputRenderTexture->GetWidth();
            outputHeight = outputRenderTexture->GetHeight();
        }

        if (!m_enabled || !m_selectedShader)
        {
            // Post-processing disabled or no shader selected, just render the input texture directly
            if (outputRenderTexture && outputRenderTexture->IsValid())
            {
                outputRenderTexture->Bind();
            }
            else
            {
                glBindFramebuffer(GL_FRAMEBUFFER, 0);
            }
            glViewport(0, 0, outputWidth, outputHeight);
            
            // Use PostProcessing shader as fallback for simple passthrough
            auto& resourceManager = ResourceManager::GetInstance();
            auto fallbackShader = resourceManager.GetShader("PostProcessing");
            if (fallbackShader && inputTexture)
            {
                GLuint textureId = inputTexture->id();
                if (textureId == 0)
                {
                    std::cerr << "PostProcessingSystem: Input texture ID is 0!" << std::endl;
                    return;
                }
                
                // Ensure fullscreen quad is initialized
                if (!m_fullscreenQuad.IsInitialized())
                {
                    std::cout << "PostProcessingSystem: FullscreenQuad not initialized, initializing now..." << std::endl;
                    m_fullscreenQuad.Initialize();
                }
                
                // Clear any previous OpenGL errors
                while (glGetError() != GL_NO_ERROR) {}
                
                glDisable(GL_DEPTH_TEST);
                
                // Use the shader first to ensure it's compiled
                // This will compile the shader if it hasn't been compiled yet
                fallbackShader->Use();
                
                // Now verify shader program is valid after Use()
                GLuint programId = fallbackShader->getProgramId();
                if (programId == 0)
                {
                    std::cerr << "PostProcessingSystem: Shader program ID is still 0 after Use()! Shader may not have compiled correctly." << std::endl;
                    glEnable(GL_DEPTH_TEST);
                    return;
                }
                
                // Check for errors after Use()
                GLenum error = glGetError();
                if (error != GL_NO_ERROR)
                {
                    std::cerr << "PostProcessingSystem: OpenGL error after shader Use(): 0x" << std::hex << error << std::dec << std::endl;
                    glEnable(GL_DEPTH_TEST);
                    return;
                }
                
                // Bind texture
                glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_2D, textureId);
                
                // Check for errors after texture bind
                error = glGetError();
                if (error != GL_NO_ERROR)
                {
                    std::cerr << "PostProcessingSystem: OpenGL error after texture bind: 0x" << std::hex << error << std::dec << std::endl;
                    glEnable(GL_DEPTH_TEST);
                    return;
                }
                
                // Set uniform
                fallbackShader->SetUniform("uScreenTexture", 0);
                
                // Check for errors after uniform set
                error = glGetError();
                if (error != GL_NO_ERROR)
                {
                    std::cerr << "PostProcessingSystem: OpenGL error after uniform set: 0x" << std::hex << error << std::dec << std::endl;
                    glEnable(GL_DEPTH_TEST);
                    return;
                }
                
                // Render fullscreen quad
                m_fullscreenQuad.Render();
                
                // Check for errors after render
                error = glGetError();
                if (error != GL_NO_ERROR)
                {
                    std::cerr << "PostProcessingSystem: OpenGL error after FullscreenQuad::Render(): 0x" << std::hex << error << std::dec << std::endl;
                }
                
                // Cleanup
                glBindTexture(GL_TEXTURE_2D, 0);
                glEnable(GL_DEPTH_TEST);
            }
            return;
        }

        if (!m_initialized || !inputTexture || !m_selectedShader)
        {
            std::cerr << "PostProcessingSystem: Cannot apply post-processing - system not properly initialized or no shader selected" << std::endl;
            return;
        }

        // Check if this is a bloom shader (needs blur passes)
        bool isBloomShader = (m_selectedShaderName == "Bloom");
        bool isBlurShader = (m_selectedShaderName == "Blur");

        if (isBloomShader && m_blurShader)
        {
            // Step 1: Extract bright areas
            // For simplicity, we'll use the input texture directly as the bloom source
            // In a full implementation, you'd render to m_bloomExtractTexture with a threshold shader
            
            // Step 2: Blur the input texture (ping-pong blur)
            // This simulates bloom by blurring bright areas
            int blurPasses = static_cast<int>(GetParameter("blurPasses"));
            blurPasses = std::max(1, std::min(blurPasses, 50));  // Clamp between 1 and 50
            int blurredTextureIndex = BlurTexture(inputTexture, blurPasses);

            // Step 3: Combine original scene with blurred bloom
            // Render to output render texture or default framebuffer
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
            
            // Bind scene texture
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

            // Apply shader parameters
            m_selectedShader->SetUniform("uGamma", GetParameter("gamma"));

            m_fullscreenQuad.Render();

            glBindTexture(GL_TEXTURE_2D, 0);
            glEnable(GL_DEPTH_TEST);
        }
        else if (isBlurShader && m_blurShader)
        {
            // For Blur shader, apply blur passes with ping-pong
            int blurPasses = static_cast<int>(GetParameter("blurPasses"));
            blurPasses = std::max(1, std::min(blurPasses, 50));  // Clamp between 1 and 50
            int blurredTextureIndex = BlurTexture(inputTexture, blurPasses);

            // Render the final blurred result to output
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
            
            // Use a simple passthrough shader to render the blurred texture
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
            // For other shaders, just apply the selected shader directly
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
            
            // Bind input texture
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, inputTexture->id());
            m_selectedShader->SetUniform("uScreenTexture", 0);

            // Apply shader parameters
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
        // Ensure bloom textures exist before using them
        if (!m_blurShader)
        {
            return -1;
        }
        
        // Create bloom textures if they don't exist but are needed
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
            // Bind the appropriate render texture
            auto& targetTexture = horizontal ? m_bloomPingPongTextures[0] : m_bloomPingPongTextures[1];
            targetTexture->Bind();
            glViewport(0, 0, m_width, m_height);

            // Bind source texture and ensure CLAMP_TO_EDGE wrapping to prevent edge bleeding
            if (i == 0)
            {
                glBindTexture(GL_TEXTURE_2D, input->id());
            }
            else
            {
                auto& sourceTexture = horizontal ? m_bloomPingPongTextures[1] : m_bloomPingPongTextures[0];
                glBindTexture(GL_TEXTURE_2D, sourceTexture->GetColorTexture()->id());
            }
            
            // Explicitly set wrapping mode to CLAMP_TO_EDGE to prevent edge bleeding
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

    void PostProcessingSystem::ReinitializeFullscreenQuad()
    {
        // Cleanup existing quad
        m_fullscreenQuad.Cleanup();
        // Reinitialize in current context
        m_fullscreenQuad.Initialize();
        std::cout << "PostProcessingSystem: FullscreenQuad reinitialized for new context" << std::endl;
    }

    void PostProcessingSystem::SetEnabled(bool enabled)
    {
        bool previousNeededBloom = NeedsBloomTextures();
        m_enabled = enabled;
        bool nowNeedsBloom = NeedsBloomTextures();
        
        // Create or destroy bloom textures based on new state
        if (nowNeedsBloom && !previousNeededBloom)
        {
            // Need to create bloom textures
            if (m_initialized)
            {
                CreateBloomTextures();
            }
        }
        else if (!nowNeedsBloom && previousNeededBloom)
        {
            // No longer need bloom textures
            DestroyBloomTextures();
        }
    }

    void PostProcessingSystem::Cleanup()
    {
        // Destroy bloom textures if they exist
        DestroyBloomTextures();
        
        // Cleanup fullscreen quad VAO/VBO
        m_fullscreenQuad.Cleanup();

        m_initialized = false;
    }

    bool PostProcessingSystem::NeedsBloomTextures() const
    {
        // Bloom textures are needed for Bloom and Blur shaders
        return m_enabled && (m_selectedShaderName == "Bloom" || m_selectedShaderName == "Blur");
    }

    void PostProcessingSystem::CreateBloomTextures()
    {
        // Only create if they don't already exist
        if (m_bloomPingPongTextures[0] && m_bloomPingPongTextures[1])
        {
            // Already exist, just resize if needed
            if (m_bloomPingPongTextures[0]->GetWidth() != m_width || m_bloomPingPongTextures[0]->GetHeight() != m_height)
            {
                m_bloomPingPongTextures[0]->Resize(m_width, m_height);
                m_bloomPingPongTextures[1]->Resize(m_width, m_height);
            }
            return;
        }

        // Create ping-pong textures for blur
        m_bloomPingPongTextures[0] = std::make_shared<RenderTexture>();
        if (!m_bloomPingPongTextures[0]->Create(m_width, m_height))
        {
            std::cerr << "PostProcessingSystem: Failed to create bloom ping-pong texture 0!" << std::endl;
            m_bloomPingPongTextures[0].reset();
            return;
        }

        m_bloomPingPongTextures[1] = std::make_shared<RenderTexture>();
        if (!m_bloomPingPongTextures[1]->Create(m_width, m_height))
        {
            std::cerr << "PostProcessingSystem: Failed to create bloom ping-pong texture 1!" << std::endl;
            m_bloomPingPongTextures[1].reset();
            // Cleanup the first one if second failed
            if (m_bloomPingPongTextures[0])
            {
                m_bloomPingPongTextures[0]->Cleanup();
                m_bloomPingPongTextures[0].reset();
            }
            return;
        }

        std::cout << "PostProcessingSystem: Created bloom ping-pong textures (" << m_width << "x" << m_height << ")" << std::endl;
    }

    void PostProcessingSystem::DestroyBloomTextures()
    {
        // Cleanup and destroy bloom textures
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
        
        // Note: m_bloomExtractTexture is not used in the current implementation, but clean it up if it exists
        if (m_bloomExtractTexture)
        {
            m_bloomExtractTexture->Cleanup();
            m_bloomExtractTexture.reset();
        }
        
        std::cout << "PostProcessingSystem: Destroyed bloom textures" << std::endl;
    }
}
