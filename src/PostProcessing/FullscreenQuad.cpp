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

        // Fullscreen quad vertices
        float quadVertices[] = {
            -1.0f,  1.0f,  0.0f, 1.0f,  
            -1.0f, -1.0f,  0.0f, 0.0f, 
             1.0f, -1.0f,  1.0f, 0.0f,  

            -1.0f,  1.0f,  0.0f, 1.0f,  
             1.0f, -1.0f,  1.0f, 0.0f,  
             1.0f,  1.0f,  1.0f, 1.0f   
        };

        // VAO
        glGenVertexArrays(1, &m_vao);
        glBindVertexArray(m_vao);

        // VBO
        glGenBuffers(1, &m_vbo);
        glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(quadVertices), quadVertices, GL_STATIC_DRAW);

        // vertex attributes
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);

        // tex coords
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

        while (glGetError() != GL_NO_ERROR) 
        {

        }
        
        glBindVertexArray(m_vao);
        
        // Bind errors check
        GLenum error = glGetError();
        if (error != GL_NO_ERROR)
        {
            std::cerr << "FullscreenQuad: OpenGL error after VAO bind" << std::endl;
            glBindVertexArray(0);
            return;
        }
        
        glDrawArrays(GL_TRIANGLES, 0, 6);
        
        // Draw errors check
        error = glGetError();
        if (error != GL_NO_ERROR)
        {
            std::cerr << "FullscreenQuad: OpenGL error after glDrawArrays" << std::endl;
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
