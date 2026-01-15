#pragma once

#include "FullscreenQuad.h"
#include "RenderTexture.h"
#include "Shader.h"
#include "Texture.h"
#include <memory>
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
         * @brief Set bloom threshold (brightness threshold for bloom extraction)
         */
        void SetBloomThreshold(float threshold) { m_bloomThreshold = threshold; }

        /**
         * @brief Set gamma correction value
         */
        void SetGamma(float gamma) { m_gamma = gamma; }

        /**
         * @brief Enable or disable post-processing
         */
        void SetEnabled(bool enabled) { m_enabled = enabled; }

        /**
         * @brief Check if post-processing is enabled
         */
        bool IsEnabled() const { return m_enabled; }

        /**
         * @brief Set bloom effect intensity (0.0 = no bloom, 1.0 = full bloom)
         */
        void SetBloomIntensity(float intensity) { m_bloomIntensity = intensity; }

        /**
         * @brief Get bloom intensity
         */
        float GetBloomIntensity() const { return m_bloomIntensity; }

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
         * @brief Render fullscreen quad with shader and texture
         */
        void RenderFullscreenQuad(std::shared_ptr<Shader> shader, std::shared_ptr<Texture> texture, int textureUnit = 0);

        /**
         * @brief Extract bright areas from scene (for bloom)
         */
        void ExtractBrightAreas(std::shared_ptr<Texture> input);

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
        std::shared_ptr<Shader> m_postProcessingShader;  // PostProcessing shader
        std::shared_ptr<Shader> m_bloomShader;           // Bloom combine shader
        std::shared_ptr<Shader> m_blurShader;            // Blur shader

        int m_width;
        int m_height;
        float m_bloomThreshold;
        float m_gamma;
        float m_bloomIntensity;
        bool m_enabled;
        bool m_initialized;
    };
}
