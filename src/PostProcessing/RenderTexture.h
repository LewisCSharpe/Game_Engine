#pragma once

#include <GL/glew.h>
#include <memory>
#include "Texture.h"

namespace ENGINE
{
    /**
     * @brief Render texture (framebuffer) for render to texture operations
     */
    class RenderTexture
    {
    public:
        RenderTexture();
        ~RenderTexture();

        /**
         * @brief Delete copy constructor
         */
        RenderTexture(const RenderTexture&) = delete;
        /**
         * @brief Delete assignment operator
         */
        RenderTexture& operator=(const RenderTexture&) = delete;

        /**
         * @brief Create render texture with color and depth attachments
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
         */
        void Resize(int width, int height);

        /**
         * @brief Get the color texture attachment
         */
        std::shared_ptr<Texture> GetColorTexture() const { return m_colorTexture; }

        /**
         * @brief Get the framebuffer ID
         */
        GLuint GetFBO() const { return m_fbo; }

        /**
         * @brief Get the renderbuffer ID (depth attachment)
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
        GLuint m_fbo;              
        GLuint m_rbo;            
        std::shared_ptr<Texture> m_colorTexture;  
        int m_width;
        int m_height;
        bool m_valid;
    };
}
