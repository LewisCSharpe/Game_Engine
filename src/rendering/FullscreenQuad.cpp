#include "FullscreenQuad.h"
#include <iostream>

namespace ENGINE
{
    FullscreenQuad::FullscreenQuad()
        : m_vao(0)
        , m_vbo(0)
        , m_initialized(false)
    {
    }

    FullscreenQuad::~FullscreenQuad()
    {
        Cleanup();
    }

    void FullscreenQuad::Initialize()
    {
        if (m_initialized)
        {
            return;
        }

        // Fullscreen quad vertices (in NDC space: -1 to 1)
        // Position (x, y) and texture coordinates (u, v)
        float quadVertices[] = {
            // Positions   // TexCoords
            -1.0f,  1.0f,  0.0f, 1.0f,  // Top-left
            -1.0f, -1.0f,  0.0f, 0.0f,  // Bottom-left
             1.0f, -1.0f,  1.0f, 0.0f,  // Bottom-right

            -1.0f,  1.0f,  0.0f, 1.0f,  // Top-left
             1.0f, -1.0f,  1.0f, 0.0f,  // Bottom-right
             1.0f,  1.0f,  1.0f, 1.0f   // Top-right
        };

        // Generate and bind VAO
        glGenVertexArrays(1, &m_vao);
        glBindVertexArray(m_vao);

        // Generate and bind VBO
        glGenBuffers(1, &m_vbo);
        glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(quadVertices), quadVertices, GL_STATIC_DRAW);

        // Set vertex attributes
        // Position attribute (location 0)
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);

        // Texture coordinate attribute (location 1)
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
        glEnableVertexAttribArray(1);

        // Unbind
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        glBindVertexArray(0);

        m_initialized = true;
        std::cout << "FullscreenQuad: Initialized successfully" << std::endl;
    }

    void FullscreenQuad::Render()
    {
        if (!m_initialized)
        {
            std::cerr << "FullscreenQuad: Cannot render uninitialized quad" << std::endl;
            return;
        }

        // Clear any previous errors
        while (glGetError() != GL_NO_ERROR) {}
        
        glBindVertexArray(m_vao);
        
        // Check for errors after VAO bind
        GLenum error = glGetError();
        if (error != GL_NO_ERROR)
        {
            std::cerr << "FullscreenQuad: OpenGL error after VAO bind: 0x" << std::hex << error << std::dec << std::endl;
            glBindVertexArray(0);
            return;
        }
        
        glDrawArrays(GL_TRIANGLES, 0, 6);
        
        // Check for errors after draw
        error = glGetError();
        if (error != GL_NO_ERROR)
        {
            std::cerr << "FullscreenQuad: OpenGL error after glDrawArrays: 0x" << std::hex << error << std::dec << std::endl;
        }
        
        glBindVertexArray(0);
    }

    void FullscreenQuad::Cleanup()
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
