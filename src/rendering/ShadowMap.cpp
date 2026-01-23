#include "ShadowMap.h"
#include <iostream>

namespace ENGINE
{
    ShadowMap::ShadowMap()
        : m_fbo(0)
        , m_depthTexture(0)
        , m_resolution(0)
        , m_lightSpaceMatrix(1.0f)
        , m_valid(false)
    {
    }

    ShadowMap::~ShadowMap()
    {
        Cleanup();
    }

    bool ShadowMap::Create(int resolution)
    {
        if (resolution <= 0)
        {
            std::cerr << "ShadowMap: Invalid resolution: " << resolution << std::endl;
            return false;
        }

        // Cleanup existing resources if any
        Cleanup();

        m_resolution = resolution;

        // Generate framebuffer
        glGenFramebuffers(1, &m_fbo);
        glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);

        // Generate depth texture
        glGenTextures(1, &m_depthTexture);
        glBindTexture(GL_TEXTURE_2D, m_depthTexture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, 
                     m_resolution, m_resolution, 0, 
                     GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
        
        // Set texture parameters for shadow mapping
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
        
        // Set border color to white (areas outside shadow map are not in shadow)
        float borderColor[] = { 1.0f, 1.0f, 1.0f, 1.0f };
        glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);

        // Attach depth texture to framebuffer
        glFramebufferTexture2D(
            GL_FRAMEBUFFER,
            GL_DEPTH_ATTACHMENT,
            GL_TEXTURE_2D,
            m_depthTexture,
            0
        );

        // Explicitly tell OpenGL we're not drawing any color data
        glDrawBuffer(GL_NONE);
        glReadBuffer(GL_NONE);

        // Check framebuffer completeness
        GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
        if (status != GL_FRAMEBUFFER_COMPLETE)
        {
            std::cerr << "ShadowMap: Framebuffer not complete! Status: 0x" << std::hex << status << std::dec << std::endl;
            Cleanup();
            return false;
        }

        // Unbind framebuffer
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glBindTexture(GL_TEXTURE_2D, 0);

        m_valid = true;
        std::cout << "ShadowMap: Created successfully (" << resolution << "x" << resolution << ")" << std::endl;
        return true;
    }

    void ShadowMap::Bind()
    {
        if (!m_valid)
        {
            std::cerr << "ShadowMap: Cannot bind invalid shadow map" << std::endl;
            return;
        }
        glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
        glViewport(0, 0, m_resolution, m_resolution);
    }

    void ShadowMap::Unbind()
    {
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }

    void ShadowMap::UpdateLightSpaceMatrix(
        const glm::vec3& lightPosition,
        const glm::vec3& lightDirection,
        float orthoSize,
        float nearPlane,
        float farPlane)
    {
        // Calculate view matrix (looking from light position in light direction)
        glm::vec3 lightTarget = lightPosition + lightDirection;
        glm::mat4 lightView = glm::lookAt(lightPosition, lightTarget, glm::vec3(0.0f, 1.0f, 0.0f));

        // Calculate orthographic projection matrix
        glm::mat4 lightProjection = glm::ortho(
            -orthoSize, orthoSize,  // Left, right
            -orthoSize, orthoSize,  // Bottom, top
            nearPlane, farPlane     // Near, far
        );

        // Combine to get light space matrix
        m_lightSpaceMatrix = lightProjection * lightView;
    }

    void ShadowMap::Resize(int resolution)
    {
        if (resolution <= 0)
        {
            std::cerr << "ShadowMap: Invalid resize resolution: " << resolution << std::endl;
            return;
        }

        // Only recreate if resolution actually changed (or texture is invalid)
        if (m_valid && m_resolution == resolution)
        {
            return;  // Already correct size, no need to recreate
        }

        // Cleanup existing resources first (this will unbind and delete)
        Cleanup();

        // Small delay to ensure OpenGL has processed the deletions
        // This helps prevent memory buildup
        glFlush();

        // Recreate with new resolution
        Create(resolution);
    }

    void ShadowMap::Cleanup()
    {
        if (m_fbo == 0 && m_depthTexture == 0)
        {
            // Already cleaned up
            return;
        }

        // Unbind framebuffer if it's currently bound
        GLint currentFBO = 0;
        glGetIntegerv(GL_FRAMEBUFFER_BINDING, &currentFBO);
        if (currentFBO == static_cast<GLint>(m_fbo))
        {
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
        }

        // Delete framebuffer first (this will detach the texture)
        if (m_fbo != 0)
        {
            glDeleteFramebuffers(1, &m_fbo);
            m_fbo = 0;
        }

        // Delete texture (OpenGL will automatically unbind it if bound)
        if (m_depthTexture != 0)
        {
            glDeleteTextures(1, &m_depthTexture);
            m_depthTexture = 0;
        }

        // Force OpenGL to process the deletions immediately
        // This ensures memory is actually freed before we continue
        glFlush();
        glFinish();

        m_valid = false;
        m_resolution = 0;
    }
}
