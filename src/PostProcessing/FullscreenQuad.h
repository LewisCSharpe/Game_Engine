#pragma once

#include <GL/glew.h>

namespace ENGINE
{
    /**
     * @brief Helper class for rendering fullscreen quads (used in post-processing)
     */
    class FullscreenQuad
    {
    public:
        FullscreenQuad();
        ~FullscreenQuad();

        // Disable copy constructor and assignment
        FullscreenQuad(const FullscreenQuad&) = delete;
        FullscreenQuad& operator=(const FullscreenQuad&) = delete;

        /**
         * @brief Initialize the fullscreen quad VAO/VBO
         */
        void Initialize();

        /**
         * @brief Render the fullscreen quad
         */
        void Render();

        /**
         * @brief Cleanup OpenGL resources
         */
        void Cleanup();

        /**
         * @brief Check if the quad is initialized
         */
        bool IsInitialized() const { return m_initialized; }

    private:
        GLuint m_vao;
        GLuint m_vbo;
        bool m_initialized;
    };
}
