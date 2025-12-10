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
        // Load model if path is specified
        if (!m_modelPath.empty())
        {
            SetModel(m_modelPath);
        }

        // Load texture if path is specified
        if (!m_texturePath.empty())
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
        // In a real implementation, you'd use ResourceManager here
        // m_model = ResourceManager::GetInstance().GetModel(modelPath);
        m_model = std::make_shared<Model>(modelPath);
        std::cout << "Loaded model: " << modelPath << std::endl;
    }

    void RenderComponent::SetTexture(const std::string& texturePath)
    {
        m_texturePath = texturePath;
        // In a real implementation, you'd use ResourceManager here
        // m_texture = ResourceManager::GetInstance().GetTexture(texturePath);
        m_texture = std::make_shared<Texture>(texturePath);
        std::cout << "Loaded texture: " << texturePath << std::endl;
    }

    void RenderComponent::SetColor(const glm::vec4& color)
    {
        m_color = color;
        // Create a color texture
        m_texture = std::make_shared<Texture>(color);
        std::cout << "Set color to: ("
            << color.r << ", " << color.g << ", " << color.b << ", " << color.a
            << ")" << std::endl;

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
        m_shaderName = shaderName;
    }
}