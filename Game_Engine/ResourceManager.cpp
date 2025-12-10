#include "ResourceManager.h"
#include "Model.h"
#include "Texture.h"
#include "Shader.h"
#include <iostream>
#include <functional>

namespace ENGINE
{
    ResourceManager& ResourceManager::GetInstance()
    {
        static ResourceManager instance;
        return instance;
    }

    std::shared_ptr<Model> ResourceManager::GetModel(const std::string& path)
    {
        auto it = m_models.find(path);
        if (it != m_models.end())
        {
            return it->second;
        }

        try
        {
            auto model = std::make_shared<Model>(path);
            m_models[path] = model;
            std::cout << "Loaded and cached model: " << path << std::endl;
            return model;
        }
        catch (const std::exception& e)
        {
            std::cerr << "Failed to load model: " << path << " - " << e.what() << std::endl;
            return nullptr;
        }
    }

    void ResourceManager::UnloadModel(const std::string& path)
    {
        m_models.erase(path);
    }

    void ResourceManager::ClearModels()
    {
        m_models.clear();
    }

    std::shared_ptr<Texture> ResourceManager::GetTexture(const std::string& path)
    {
        auto it = m_textures.find(path);
        if (it != m_textures.end())
        {
            return it->second;
        }

        try
        {
            auto texture = std::make_shared<Texture>(path);
            m_textures[path] = texture;
            std::cout << "Loaded and cached texture: " << path << std::endl;
            return texture;
        }
        catch (const std::exception& e)
        {
            std::cerr << "Failed to load texture: " << path << " - " << e.what() << std::endl;
            return nullptr;
        }
    }

    size_t ResourceManager::GenerateColorKey(const glm::vec4& color) const
    {
        // Create a hash from the color values
        std::hash<float> hasher;
        size_t seed = 0;
        seed ^= hasher(color.r) + 0x9e3779b9 + (seed << 6) + (seed >> 2);
        seed ^= hasher(color.g) + 0x9e3779b9 + (seed << 6) + (seed >> 2);
        seed ^= hasher(color.b) + 0x9e3779b9 + (seed << 6) + (seed >> 2);
        seed ^= hasher(color.a) + 0x9e3779b9 + (seed << 6) + (seed >> 2);
        return seed;
    }

    std::shared_ptr<Texture> ResourceManager::CreateColorTexture(const glm::vec4& color)
    {
        auto key = GenerateColorKey(color);
        auto it = m_colorTextures.find(key);
        if (it != m_colorTextures.end())
        {
            return it->second;
        }

        auto texture = std::make_shared<Texture>(color);
        m_colorTextures[key] = texture;
        std::cout << "Created and cached color texture: ("
            << color.r << ", " << color.g << ", " << color.b << ", " << color.a
            << ")" << std::endl;
        return texture;
    }

    void ResourceManager::UnloadTexture(const std::string& path)
    {
        m_textures.erase(path);
    }

    void ResourceManager::ClearTextures()
    {
        m_textures.clear();
        m_colorTextures.clear();
    }

    std::shared_ptr<Shader> ResourceManager::GetShader(const std::string& name)
    {
        auto it = m_shaders.find(name);
        if (it != m_shaders.end())
        {
            return it->second;
        }

        std::cerr << "Shader not found: " << name << std::endl;
        return nullptr;
    }

    void ResourceManager::RegisterShader(const std::string& name, std::shared_ptr<Shader> shader)
    {
        m_shaders[name] = shader;
        std::cout << "Registered shader: " << name << std::endl;
    }

    void ResourceManager::UnloadShader(const std::string& name)
    {
        m_shaders.erase(name);
    }

    void ResourceManager::ClearShaders()
    {
        m_shaders.clear();
    }

    void ResourceManager::ClearAll()
    {
        ClearModels();
        ClearTextures();
        ClearShaders();
        std::cout << "ResourceManager cleared all resources" << std::endl;
    }
}