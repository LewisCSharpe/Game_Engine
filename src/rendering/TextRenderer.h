#pragma once

#include <string>
#include <memory>
#include <glm/glm.hpp>

namespace ENGINE
{
    class Shader;
    class Font;

    /**
     * @brief Text renderer for rendering text using fonts
     */
    class TextRenderer
    {
    public:
        TextRenderer();
        ~TextRenderer();

        /**
         * @brief Initialize text renderer
         */
        void Initialize();

        /**
         * @brief Set the font to use for rendering
         */
        void SetFont(std::shared_ptr<Font> font) { m_font = font; }

        /**
         * @brief Render text at screen position
         */
        void RenderText(const std::string& text, const glm::vec2& position, float scale, const glm::vec4& color, int screenWidth, int screenHeight, std::shared_ptr<Shader> shader);

        /**
         * @brief Cleanup resources
         */
        void Cleanup();

    private:
        /**
         * @brief Create quad for text rendering
         */
        void CreateQuad();

        unsigned int m_vao;
        unsigned int m_vbo;
        unsigned int m_ebo;
        bool m_initialized;
        std::shared_ptr<Font> m_font;
    };
}
