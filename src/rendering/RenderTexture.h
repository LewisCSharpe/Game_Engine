#pragma once

#include <GL/glew.h>
#include <memory>
#include "Texture.h"

namespace ENGINE
{
    /**
     * @brief Render texture (framebuffer) for render-to-texture operations
     */
    class RenderTexture
    {
    public:
        RenderTexture();
        ~RenderTexture();

        // Disable copy constructor and assignment
        RenderTexture(const RenderTexture&) = delete;
        RenderTexture& operator=(const RenderTexture&) = delete;

        /**
         * @brief Create render texture with color and depth attachments
         * @param width Width of the render texture
         * @param height Height of the render texture
         * @return True if creation was successful
         */
        bool Create(int width, int height);

        /**
         * @brief Bind this framebuffer for rendering
         */
        void Bind();

        /**
         * @brief Unbind this framebuffer (bind default framebuffer 0)
         */
        void Unbind();

        /**
         * @brief Resize the render texture
         * @param width New width
         * @param height New height
         */
        void Resize(int width, int height);

        /**
         * @brief Get the color texture attachment
         * @return Shared pointer to the color texture
         */
        std::shared_ptr<Texture> GetColorTexture() const { return m_colorTexture; }

        /**
         * @brief Get the framebuffer ID
         * @return OpenGL framebuffer ID
         */
        GLuint GetFBO() const { return m_fbo; }

        /**
         * @brief Get the renderbuffer ID (depth attachment)
         * @return OpenGL renderbuffer ID
         */
        GLuint GetRBO() const { return m_rbo; }

        /**
         * @brief Get the width of the render texture
         */
        int GetWidth() const { return m_width; }

        /**
         * @brief Get the height of the render texture
         */
        int GetHeight() const { return m_height; }

        /**
         * @brief Check if the render texture is valid
         */
        bool IsValid() const { return m_fbo != 0 && m_valid; }

        /**
         * @brief Cleanup OpenGL resources
         */
        void Cleanup();

    private:
        GLuint m_fbo;              // Framebuffer object
        GLuint m_rbo;              // Renderbuffer object (for depth)
        std::shared_ptr<Texture> m_colorTexture;  // Color texture attachment
        int m_width;
        int m_height;
        bool m_valid;
    };
}
