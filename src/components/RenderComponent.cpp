#include "RenderComponent.h"
#include "Model.h"
#include "Texture.h"
#include "Shader.h"
#include "ResourceManager.h"
#include <iostream>

namespace ENGINE
{
    RenderComponent::RenderComponent() = default;

    RenderComponent::RenderComponent(const std::string& modelPath)
        : m_modelPath(modelPath), m_shaderName("default")
    {
    }

    RenderComponent::RenderComponent(const std::string& modelPath, const std::string& texturePath)
        : m_modelPath(modelPath), m_texturePath(texturePath), m_shaderName("default")
    {
    }

    void RenderComponent::OnStart()
    {
        // Load model if path is specified and not allready set
        if (!m_modelPath.empty() && m_model == nullptr)
        {
            SetModel(m_modelPath);
        }

        // Load texture if path is specified and not allready set
        if (!m_texturePath.empty() && m_texture == nullptr)
        {
            SetTexture(m_texturePath);
        }
    }

    void RenderComponent::OnDraw()
    {
        // This would be called by a RenderSystem
        // For now, we'll just note that drawing happens
        // std::cout << "RenderComponent::OnDraw() called" << std::endl;
    }

    void RenderComponent::OnDestroy()
    {
        m_model.reset();
        m_texture.reset();
        m_shader.reset();
    }

    void RenderComponent::SetModel(const std::string& modelPath)
    {
        m_modelPath = modelPath;
        // Use ResourceManager to load and cache the model
        m_model = ResourceManager::GetInstance().GetModel(modelPath);

        if (m_model)
        {
            std::cout << "Loaded model via ResourceManager: " << modelPath << std::endl;
        }
        else
        {
            std::cerr << "Failed to load model: " << modelPath << std::endl;
        }
    }

    void RenderComponent::SetTexture(const std::string& texturePath)
    {
        m_texturePath = texturePath;
        // Use ResourceManager to load and cache the texture
        m_texture = ResourceManager::GetInstance().GetTexture(texturePath);

        if (m_texture)
        {
            std::cout << "Loaded texture via ResourceManager: " << texturePath << std::endl;
        }
        else
        {
            std::cerr << "Failed to load texture: " << texturePath << std::endl;
        }
    }

    void RenderComponent::SetColor(const glm::vec4& color)
    {
        m_color = color;
        // Use ResourceManager to create and cache the color texture
        m_texture = ResourceManager::GetInstance().CreateColorTexture(color);

        if (m_texture)
        {
            std::cout << "Set color via ResourceManager: ("
                << color.r << ", " << color.g << ", " << color.b << ", " << color.a
                << ")" << std::endl;
        }

        // Check if color has transparency
        if (color.a < 1.0f)
        {
            m_transparent = true;
        }
    }

    void RenderComponent::SetShader(std::shared_ptr<Shader> shader)
    {
        m_shader = shader;
    }

    void RenderComponent::SetShaderName(std::string shaderName)
    {
        if (!shaderName.empty())
        {
            auto& resourceManager = ResourceManager::GetInstance();
            if (resourceManager.IsPostProcessingShader(shaderName))
            {
                std::cerr << "RenderComponent: Cannot use post-processing shader '" << shaderName 
                          << "' in RenderComponent. Post-processing shaders can only be used in PostProcessingSystem." << std::endl;
                return;
            }
        }
        m_shaderName = shaderName;
        
        // Resolve shader object from name
        if (!shaderName.empty())
        {
            auto& resourceManager = ResourceManager::GetInstance();
            m_shader = resourceManager.GetShader(shaderName);
            if (!m_shader)
            {
                std::cerr << "RenderComponent: Shader '" << shaderName << "' not found!" << std::endl;
            }
        }
        else
        {
            m_shader.reset();
        }
    }
}