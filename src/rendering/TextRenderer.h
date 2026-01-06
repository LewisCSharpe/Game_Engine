#pragma once

#include <string>
#include <memory>
#include <glm/glm.hpp>

namespace ENGINE
{
    class Shader;

    /**
     * @brief Simple text renderer for GUI text
     * Basic implementation using quads - can be enhanced with proper font rendering later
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
         * @brief Render text at screen position
         * @param text Text to render
         * @param position Screen-space position (bottom-left origin)
         * @param scale Text scale
         * @param color Text color (RGBA)
         * @param screenWidth Screen width
         * @param screenHeight Screen height
         */
        void RenderText(const std::string& text, const glm::vec2& position, float scale, 
                       const glm::vec4& color, int screenWidth, int screenHeight);

        /**
         * @brief Cleanup resources
         */
        void Cleanup();

    private:
        void CreateQuad();

        unsigned int m_vao;
        unsigned int m_vbo;
        bool m_initialized;
    };
}
