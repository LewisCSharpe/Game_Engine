#include "TextRenderer.h"
#include "Shader.h"
#include <GL/glew.h>
#include <iostream>

namespace ENGINE
{
    TextRenderer::TextRenderer()
        : m_vao(0)
        , m_vbo(0)
        , m_initialized(false)
    {
    }

    TextRenderer::~TextRenderer()
    {
        Cleanup();
    }

    void TextRenderer::Initialize()
    {
        if (m_initialized) return;
        CreateQuad();
        m_initialized = true;
    }

    void TextRenderer::CreateQuad()
    {
        // Simple quad for character rendering
        // For now, we'll render text as simple colored rectangles
        // This can be enhanced later with proper font texture atlas
        float vertices[] = {
            // Position (x, y) and texture coordinates (u, v)
            0.0f, 0.0f, 0.0f, 0.0f,  // Bottom-left
            1.0f, 0.0f, 1.0f, 0.0f,  // Bottom-right
            1.0f, 1.0f, 1.0f, 1.0f,  // Top-right
            0.0f, 1.0f, 0.0f, 1.0f   // Top-left
        };

        unsigned int indices[] = {
            0, 1, 2,
            2, 3, 0
        };

        glGenVertexArrays(1, &m_vao);
        glGenBuffers(1, &m_vbo);
        unsigned int ebo;
        glGenBuffers(1, &ebo);

        glBindVertexArray(m_vao);

        glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

        // Position attribute (location 0)
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);

        // Texture coordinate attribute (location 1)
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
        glEnableVertexAttribArray(1);

        glBindVertexArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
        glDeleteBuffers(1, &ebo);
    }

    void TextRenderer::RenderText(const std::string& text, const glm::vec2& position, float scale,
                                  const glm::vec4& color, int screenWidth, int screenHeight)
    {
        if (!m_initialized)
        {
            Initialize();
        }

        // For now, render text as a simple colored rectangle per character
        // This is a placeholder - can be enhanced with proper font rendering
        // For the demo, we'll just render a small rectangle to indicate text position
        
        // Character size (approximate)
        float charWidth = 8.0f * scale;
        float charHeight = 12.0f * scale;
        
        // Render each character as a small rectangle
        // This is a very basic implementation - in a real system, you'd use a font texture atlas
        for (size_t i = 0; i < text.length(); ++i)
        {
            float x = position.x + i * charWidth;
            float y = position.y;
            
            // Create quad vertices for this character
            float x1 = x;
            float y1 = y;
            float x2 = x + charWidth;
            float y2 = y + charHeight;

            float vertices[] = {
                x1, y1, 0.0f, 0.0f,
                x2, y1, 1.0f, 0.0f,
                x2, y2, 1.0f, 1.0f,
                x1, y2, 0.0f, 1.0f
            };

            glBindVertexArray(m_vao);
            glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
            glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_DYNAMIC_DRAW);
            glBindBuffer(GL_ARRAY_BUFFER, 0);

            // Note: This requires a shader to be bound externally
            // The shader should set uScreenSize, uColor, and uUseTexture uniforms
            // For now, we'll just set up the geometry - the actual rendering
            // will be done by the caller with the appropriate shader

            glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
        }

        glBindVertexArray(0);
    }

    void TextRenderer::Cleanup()
    {
        if (m_vbo != 0)
        {
            glDeleteBuffers(1, &m_vbo);
            m_vbo = 0;
        }
        if (m_vao != 0)
        {
            glDeleteVertexArrays(1, &m_vao);
            m_vao = 0;
        }
        m_initialized = false;
    }
}
