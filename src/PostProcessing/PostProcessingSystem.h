#pragma once

#include "FullscreenQuad.h"
#include "RenderTexture.h"
#include "Shader.h"
#include "Texture.h"
#include <memory>
#include <unordered_map>
#include <string>
#include <GL/glew.h>

namespace ENGINE
{
    /**
     * @brief Post-processing system for applying effects like bloom
     */
    class PostProcessingSystem
    {
    public:
        PostProcessingSystem();
        ~PostProcessingSystem();

        /**
         * @brief Initialize post-processing system
         * @param width Screen width
         * @param height Screen height
         */
        void Initialize(int width, int height);

        /**
         * @brief Apply bloom effect to input texture
         * @param inputTexture Scene texture to process
         * @param outputRenderTexture Output render texture (can be nullptr to render to default framebuffer)
         */
        void ApplyBloom(std::shared_ptr<Texture> inputTexture, std::shared_ptr<RenderTexture> outputRenderTexture = nullptr);

        /**
         * @brief Resize post-processing buffers
         * @param width New width
         * @param height New height
         */
        void Resize(int width, int height);

        /**
         * @brief Cleanup resources
         */
        void Cleanup();

        /**
         * @brief Set post-processing shader by name
         */
        void SetPostProcessingShader(const std::string& shaderName);

        /**
         * @brief Get currently selected post-processing shader name
         */
        std::string GetPostProcessingShaderName() const { return m_selectedShaderName; }

        /**
         * @brief Set shader parameter
         */
        void SetParameter(const std::string& name, float value) { m_shaderParameters[name] = value; }

        /**
         * @brief Get shader parameter
         */
        float GetParameter(const std::string& name) const
        {
            auto it = m_shaderParameters.find(name);
            return (it != m_shaderParameters.end()) ? it->second : 0.0f;
        }

        /**
         * @brief Get all shader parameters
         */
        const std::unordered_map<std::string, float>& GetAllParameters() const { return m_shaderParameters; }

        /**
         * @brief Enable or disable post-processing
         */
        void SetEnabled(bool enabled);

        /**
         * @brief Check if post-processing is enabled
         */
        bool IsEnabled() const { return m_enabled; }

        /**
         * @brief Check if post-processing system is initialized
         */
        bool IsInitialized() const { return m_initialized; }

        /**
         * @brief Reinitialize fullscreen quad (useful after context switch)
         */
        void ReinitializeFullscreenQuad();

    private:
        /**
         * @brief Check if bloom textures are needed based on current shader
         */
        bool NeedsBloomTextures() const;

        /**
         * @brief Create bloom render textures if needed
         */
        void CreateBloomTextures();

        /**
         * @brief Destroy bloom render textures
         */
        void DestroyBloomTextures();

        /**
         * @brief Render fullscreen quad with shader and texture
         */
        void RenderFullscreenQuad(std::shared_ptr<Shader> shader, std::shared_ptr<Texture> texture, int textureUnit = 0);

        /**
         * @brief Apply blur to texture (ping-pong between two render textures)
         * @return Index (0 or 1) of the ping-pong texture containing the final blurred result
         */
        int BlurTexture(std::shared_ptr<Texture> input, int blurPasses = 10);

        FullscreenQuad m_fullscreenQuad;

        // Bloom render textures (ping-pong for blur)
        std::shared_ptr<RenderTexture> m_bloomExtractTexture;
        std::shared_ptr<RenderTexture> m_bloomPingPongTextures[2];

        // Shaders
        std::shared_ptr<Shader> m_selectedShader;        // Currently selected post-processing shader
        std::shared_ptr<Shader> m_blurShader;           // Blur shader (used for bloom effects)
        std::string m_selectedShaderName;                 // Name of selected shader

        // Shader parameters
        std::unordered_map<std::string, float> m_shaderParameters;

        int m_width;
        int m_height;
        bool m_enabled;
        bool m_initialized;
    };
}
