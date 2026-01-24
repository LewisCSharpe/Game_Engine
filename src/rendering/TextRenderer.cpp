#include "TextRenderer.h"
#include "Font.h"
#include "Texture.h"
#include "Shader.h"
#include <GL/glew.h>
#include <iostream>

namespace ENGINE
{
    TextRenderer::TextRenderer()
        : m_vao(0)
        , m_vbo(0)
        , m_ebo(0)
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
        // Quad for character rendering
        float vertices[] = {
            0.0f, 0.0f, 0.0f, 0.0f,  
            1.0f, 0.0f, 1.0f, 0.0f,  
            1.0f, 1.0f, 1.0f, 1.0f,  
            0.0f, 1.0f, 0.0f, 1.0f  
        };

        unsigned int indices[] = {
            0, 1, 2,
            2, 3, 0
        };

        glGenVertexArrays(1, &m_vao);
        glGenBuffers(1, &m_vbo);
        glGenBuffers(1, &m_ebo);

        glBindVertexArray(m_vao);

        glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_DYNAMIC_DRAW);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);

        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
        glEnableVertexAttribArray(1);

        glBindVertexArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
    }

    void TextRenderer::RenderText(const std::string& text, const glm::vec2& position, float scale, const glm::vec4& color, int screenWidth, int screenHeight, std::shared_ptr<Shader> shader)
    {
        if (!m_initialized)
        {
            Initialize();
        }

        if (!m_font || !m_font->IsLoaded() || !shader)
        {
            return;
        }

        shader->Use();
        shader->SetUniform("uScreenSize", glm::vec2(screenWidth, screenHeight));
        shader->SetUniform("uColor", color);
        shader->SetUniform("uUseTexture", true);

        // Bind VAO 
        glBindVertexArray(m_vao);
        glBindBuffer(GL_ARRAY_BUFFER, m_vbo);

        float x = position.x;
        float y = position.y;

        // Render each character
        for (size_t i = 0; i < text.length(); ++i)
        {
            const Character* ch = m_font->GetCharacter(text[i]);
            if (!ch)
            {
                continue;
            }

            // Calculate character position using horizontal and vertical offset
            float xpos = x + ch->bearing.x * scale;
            float ypos = y - (ch->bearing.y + ch->size.y) * scale;

            float w = ch->size.x * scale;
            float h = ch->size.y * scale;

            // if no size then skip render, e.g. space character
            if (w > 0 && h > 0 && ch->texture)
            {
                float vertices[] = 
                {
                    xpos,     ypos,     0.0f, 0.0f,// bottom left
                    xpos + w, ypos,     1.0f, 0.0f,// bottom right
                    xpos + w, ypos + h, 1.0f, 1.0f,// top right
                    xpos,     ypos + h, 0.0f, 1.0f // top left
                };

                // Update VBO 
                glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);

                // bind character texture 
                glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_2D, ch->texture->id());
                shader->SetUniform("uTexture", 0); // Set texture unit 0

                // Render
                glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
            }

            // advance to next charcter
            x += ch->advance * scale;
        }

        // unbind everything after rendering all characters
        glBindVertexArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        glBindTexture(GL_TEXTURE_2D, 0);
    }

    void TextRenderer::Cleanup()
    {
        if (m_ebo != 0)
        {
            glDeleteBuffers(1, &m_ebo);
            m_ebo = 0;
        }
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
