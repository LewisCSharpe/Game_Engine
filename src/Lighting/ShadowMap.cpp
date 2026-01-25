#include "ShadowMap.h"
#include <iostream>

namespace ENGINE
{
    ShadowMap::ShadowMap()
        : m_fbo(0)
        , m_depthTexture(0)
        , m_resolution(0)
        , m_isCubeMap(false)
        , m_lightSpaceMatrix(1.0f)
        , m_cubeFaceMatrices()
        , m_lightPosition(0.0f)
        , m_valid(false)
    {
        // Initialize cube face matrices to identity
        for (int i = 0; i < 6; ++i)
        {
            m_cubeFaceMatrices[i] = glm::mat4(1.0f);
        }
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

        Cleanup();

        m_resolution = resolution;
        m_isCubeMap = false;

        // Generate framebuffer
        glGenFramebuffers(1, &m_fbo);
        glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);

        // depth texture
        glGenTextures(1, &m_depthTexture);
        glBindTexture(GL_TEXTURE_2D, m_depthTexture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, 
                     m_resolution, m_resolution, 0, 
                     GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
        
        // texture parameters for shadow mapping
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
        
        // Set border color to white so areas outside shadow map are not in shadow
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

        // not drawing any color data
        glDrawBuffer(GL_NONE);
        glReadBuffer(GL_NONE);

        // Check framebuffer 
        GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
        if (status != GL_FRAMEBUFFER_COMPLETE)
        {
            std::cerr << "ShadowMap: Framebuffer not complete" << std::endl;
            Cleanup();
            return false;
        }

        // Unbind framebuffer
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glBindTexture(GL_TEXTURE_2D, 0);

        m_valid = true;
        std::cout << "ShadowMap: Created 2D shadow map successfully (" << resolution << "x" << resolution << ")" << std::endl;
        return true;
    }

    bool ShadowMap::CreateCube(int resolution)
    {
        if (resolution <= 0)
        {
            std::cerr << "ShadowMap: Invalid resolution: " << resolution << std::endl;
            return false;
        }

        Cleanup();

        m_resolution = resolution;
        m_isCubeMap = true;

        // Generate framebuffer
        glGenFramebuffers(1, &m_fbo);
        glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);

        // Generate cube map texture
        glGenTextures(1, &m_depthTexture);
        glBindTexture(GL_TEXTURE_CUBE_MAP, m_depthTexture);
        
        // Create each face of the cube map
        for (unsigned int i = 0; i < 6; ++i)
        {
            glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_DEPTH_COMPONENT,
                         m_resolution, m_resolution, 0,
                         GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
        }
        
        // Texture parameters for cube shadow mapping
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

        // Attach depth texture to framebuffer (we'll attach individual faces when rendering)
        // For now, attach the first face
        glFramebufferTexture2D(
            GL_FRAMEBUFFER,
            GL_DEPTH_ATTACHMENT,
            GL_TEXTURE_CUBE_MAP_POSITIVE_X,
            m_depthTexture,
            0
        );

        // not drawing any color data
        glDrawBuffer(GL_NONE);
        glReadBuffer(GL_NONE);

        // Check framebuffer 
        GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
        if (status != GL_FRAMEBUFFER_COMPLETE)
        {
            std::cerr << "ShadowMap: Cube framebuffer not complete" << std::endl;
            Cleanup();
            return false;
        }

        // Unbind framebuffer
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glBindTexture(GL_TEXTURE_CUBE_MAP, 0);

        m_valid = true;
        std::cout << "ShadowMap: Created cube shadow map successfully (" << resolution << "x" << resolution << " per face)" << std::endl;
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

    void ShadowMap::BindCubeFace(int face)
    {
        if (!m_valid || !m_isCubeMap)
        {
            std::cerr << "ShadowMap: Cannot bind cube face - not a cube map" << std::endl;
            return;
        }
        if (face < 0 || face >= 6)
        {
            std::cerr << "ShadowMap: Invalid cube face index: " << face << std::endl;
            return;
        }
        
        glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
        
        // Attach the specific cube face to the framebuffer
        glFramebufferTexture2D(
            GL_FRAMEBUFFER,
            GL_DEPTH_ATTACHMENT,
            GL_TEXTURE_CUBE_MAP_POSITIVE_X + face,
            m_depthTexture,
            0
        );
        
        glViewport(0, 0, m_resolution, m_resolution);
    }

    void ShadowMap::Unbind()
    {
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }

    void ShadowMap::UpdateLightSpaceMatrix(const glm::vec3& lightPosition, const glm::vec3& lightDirection, float orthoSize, float nearPlane, float farPlane)
    {
        // calculate view matrix (looking from light position in light direction)
        glm::vec3 lightTarget = lightPosition + lightDirection;
        glm::mat4 lightView = glm::lookAt(lightPosition, lightTarget, glm::vec3(0.0f, 1.0f, 0.0f));

        // orthographic projection matrix
        glm::mat4 lightProjection = glm::ortho(
            -orthoSize, orthoSize,  
            -orthoSize, orthoSize,  
            nearPlane, farPlane     
        );

        m_lightSpaceMatrix = lightProjection * lightView;
    }

    void ShadowMap::UpdateCubeMatrices(const glm::vec3& lightPosition, float farPlane)
    {
        m_lightPosition = lightPosition;
        
        // Perspective projection for point light (90 degree FOV)
        float aspect = 1.0f;  // Cube map faces are square
        glm::mat4 shadowProj = glm::perspective(glm::radians(90.0f), aspect, 0.1f, farPlane);
        
        // View matrices for each cube face
        // +X, -X, +Y, -Y, +Z, -Z
        glm::vec3 directions[6] = {
            glm::vec3(1.0f, 0.0f, 0.0f),   // +X
            glm::vec3(-1.0f, 0.0f, 0.0f),  // -X
            glm::vec3(0.0f, 1.0f, 0.0f),   // +Y
            glm::vec3(0.0f, -1.0f, 0.0f),  // -Y
            glm::vec3(0.0f, 0.0f, 1.0f),   // +Z
            glm::vec3(0.0f, 0.0f, -1.0f)   // -Z
        };
        
        glm::vec3 ups[6] = {
            glm::vec3(0.0f, -1.0f, 0.0f),  // +X
            glm::vec3(0.0f, -1.0f, 0.0f),  // -X
            glm::vec3(0.0f, 0.0f, 1.0f),   // +Y
            glm::vec3(0.0f, 0.0f, -1.0f),  // -Y
            glm::vec3(0.0f, -1.0f, 0.0f),  // +Z
            glm::vec3(0.0f, -1.0f, 0.0f)   // -Z
        };
        
        for (int i = 0; i < 6; ++i)
        {
            glm::vec3 target = lightPosition + directions[i];
            glm::mat4 lightView = glm::lookAt(lightPosition, target, ups[i]);
            m_cubeFaceMatrices[i] = shadowProj * lightView;
        }
        
        // Store first matrix as default (for compatibility)
        m_lightSpaceMatrix = m_cubeFaceMatrices[0];
    }

    const glm::mat4& ShadowMap::GetCubeFaceMatrix(int face) const
    {
        if (face < 0 || face >= 6)
        {
            std::cerr << "ShadowMap: Invalid cube face index: " << face << std::endl;
            return m_lightSpaceMatrix;
        }
        return m_cubeFaceMatrices[face];
    }

    void ShadowMap::Resize(int resolution)
    {
        if (resolution <= 0)
        {
            std::cerr << "ShadowMap: Invalid resize resolution: " << resolution << std::endl;
            return;
        }

        // Only recreate if resolution actually changed 
        if (m_valid && m_resolution == resolution)
        {
            return;  
        }

        bool wasCubeMap = m_isCubeMap;
        Cleanup();

        glFlush();

        // Recreate with same type (cube or 2D)
        if (wasCubeMap)
        {
            CreateCube(resolution);
        }
        else
        {
            Create(resolution);
        }
    }

    void ShadowMap::Cleanup()
    {
        if (m_fbo == 0 && m_depthTexture == 0)
        {
            return;
        }

        // Unbind framebuffer
        GLint currentFBO = 0;
        glGetIntegerv(GL_FRAMEBUFFER_BINDING, &currentFBO);
        if (currentFBO == static_cast<GLint>(m_fbo))
        {
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
        }

        // Delete framebuffer
        if (m_fbo != 0)
        {
            glDeleteFramebuffers(1, &m_fbo);
            m_fbo = 0;
        }

        // delete texture
        if (m_depthTexture != 0)
        {
            if (m_isCubeMap)
            {
                glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
            }
            else
            {
                glBindTexture(GL_TEXTURE_2D, 0);
            }
            glDeleteTextures(1, &m_depthTexture);
            m_depthTexture = 0;
        }
        
        m_isCubeMap = false;
        m_lightPosition = glm::vec3(0.0f);
        for (int i = 0; i < 6; ++i)
        {
            m_cubeFaceMatrices[i] = glm::mat4(1.0f);
        }

        glFlush();
        glFinish();

        m_valid = false;
        m_resolution = 0;
    }
}
