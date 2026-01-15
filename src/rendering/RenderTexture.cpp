#include "RenderTexture.h"
#include <iostream>

namespace ENGINE
{
    RenderTexture::RenderTexture()
        : m_fbo(0)
        , m_rbo(0)
        , m_width(0)
        , m_height(0)
        , m_valid(false)
    {
    }

    RenderTexture::~RenderTexture()
    {
        Cleanup();
    }

    bool RenderTexture::Create(int width, int height)
    {
        if (width <= 0 || height <= 0)
        {
            std::cerr << "RenderTexture: Invalid dimensions: " << width << "x" << height << std::endl;
            return false;
        }

        // Cleanup existing resources if any
        Cleanup();

        m_width = width;
        m_height = height;

        // Generate framebuffer
        glGenFramebuffers(1, &m_fbo);
        glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);

        // Create color texture attachment
        m_colorTexture = std::make_shared<Texture>(glm::ivec2(width, height));
        
        // Attach color texture to framebuffer
        glFramebufferTexture2D(
            GL_FRAMEBUFFER,
            GL_COLOR_ATTACHMENT0,
            GL_TEXTURE_2D,
            m_colorTexture->id(),
            0
        );

        // Generate and attach depth renderbuffer
        glGenRenderbuffers(1, &m_rbo);
        glBindRenderbuffer(GL_RENDERBUFFER, m_rbo);
        glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, width, height);
        glFramebufferRenderbuffer(
            GL_FRAMEBUFFER,
            GL_DEPTH_STENCIL_ATTACHMENT,
            GL_RENDERBUFFER,
            m_rbo
        );

        // Check framebuffer completeness
        GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
        if (status != GL_FRAMEBUFFER_COMPLETE)
        {
            std::cerr << "RenderTexture: Framebuffer not complete! Status: 0x" << std::hex << status << std::dec << std::endl;
            Cleanup();
            return false;
        }

        // Unbind framebuffer
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glBindRenderbuffer(GL_RENDERBUFFER, 0);

        m_valid = true;
        std::cout << "RenderTexture: Created successfully (" << width << "x" << height << ")" << std::endl;
        return true;
    }

    void RenderTexture::Bind()
    {
        if (!m_valid)
        {
            std::cerr << "RenderTexture: Cannot bind invalid render texture" << std::endl;
            return;
        }
        glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
    }

    void RenderTexture::Unbind()
    {
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }

    void RenderTexture::Resize(int width, int height)
    {
        if (width <= 0 || height <= 0)
        {
            std::cerr << "RenderTexture: Invalid resize dimensions: " << width << "x" << height << std::endl;
            return;
        }

        // Only recreate if dimensions actually changed (or texture is invalid)
        // This prevents unnecessary recreation and logging every frame
        if (m_valid && m_width == width && m_height == height)
        {
            return;  // Already correct size, no need to recreate
        }

        // Always recreate to handle context switches
        // OpenGL resources need to be recreated when switching contexts
        Create(width, height);
    }

    void RenderTexture::Cleanup()
    {
        if (m_rbo != 0)
        {
            glDeleteRenderbuffers(1, &m_rbo);
            m_rbo = 0;
        }

        if (m_fbo != 0)
        {
            glDeleteFramebuffers(1, &m_fbo);
            m_fbo = 0;
        }

        m_colorTexture.reset();
        m_valid = false;
        m_width = 0;
        m_height = 0;
    }
}
