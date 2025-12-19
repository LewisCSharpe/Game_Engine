#include "ResourceManager.h"
#include "Model.h"
#include "Texture.h"
#include "Shader.h"
#include <iostream>
#include <functional>
#include <algorithm>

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
            std::cout << "Loaded model from resource manager" << std::endl;
            return it->second;
        }

        try
        {
            auto model = std::make_shared<Model>(path);
            m_models[path] = model;
            std::cout << "ResourceManager: Loaded new model: " << path << std::endl;
            return model;
        }
        catch (const std::exception& e)
        {
            std::cerr << "ResourceManager: Failed to load model: " << path << " - " << e.what() << std::endl;
            return nullptr;
        }
    }

    bool ResourceManager::HasModel(const std::string& path) const
    {
        return m_models.find(path) != m_models.end();
    }

    std::vector<std::string> ResourceManager::GetAllModelPaths() const
    {
        std::vector<std::string> paths;
        for (const auto& pair : m_models)
        {
            paths.push_back(pair.first);
        }
        std::sort(paths.begin(), paths.end());
        return paths;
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
            std::cout << "Loaded texture from resource manager" << std::endl;
            return it->second;
        }

        try
        {
            auto texture = std::make_shared<Texture>(path);
            m_textures[path] = texture;
            std::cout << "ResourceManager: Loaded new texture: " << path << std::endl;
            return texture;
        }
        catch (const std::exception& e)
        {
            std::cerr << "ResourceManager: Failed to load texture: " << path << " - " << e.what() << std::endl;
            return nullptr;
        }
    }

    bool ResourceManager::HasTexture(const std::string& path) const
    {
        return m_textures.find(path) != m_textures.end();
    }

    std::vector<std::string> ResourceManager::GetAllTexturePaths() const
    {
        std::vector<std::string> paths;
        for (const auto& pair : m_textures)
        {
            paths.push_back(pair.first);
        }
        std::sort(paths.begin(), paths.end());
        return paths;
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

    std::string ResourceManager::GenerateColorTextureName(const glm::vec4& color) const
    {
        char buffer[64];
        snprintf(buffer, sizeof(buffer), "color_%.2f_%.2f_%.2f_%.2f",
            color.r, color.g, color.b, color.a);
        return std::string(buffer);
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

        // Store the name for debugging
        m_colorTextureNames[key] = GenerateColorTextureName(color);

        std::cout << "ResourceManager: Created and cached color texture: ("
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
        m_colorTextureNames.clear();
    }

    std::shared_ptr<Shader> ResourceManager::GetShader(const std::string& name)
    {
        auto it = m_shaders.find(name);
        if (it != m_shaders.end())
        {
            return it->second;
        }

        std::cerr << "ResourceManager: Shader not found: " << name << std::endl;
        return nullptr;
    }

    bool ResourceManager::HasShader(const std::string& name) const
    {
        return m_shaders.find(name) != m_shaders.end();
    }

    std::vector<std::string> ResourceManager::GetAllShaderNames() const
    {
        std::vector<std::string> names;
        for (const auto& pair : m_shaders)
        {
            names.push_back(pair.first);
        }
        std::sort(names.begin(), names.end());
        return names;
    }

    void ResourceManager::RegisterShader(const std::string& name, std::shared_ptr<Shader> shader)
    {
        m_shaders[name] = shader;
        std::cout << "ResourceManager: Registered shader: " << name << std::endl;
    }

    void ResourceManager::UnloadShader(const std::string& name)
    {
        m_shaders.erase(name);
    }

    void ResourceManager::ClearShaders()
    {
        m_shaders.clear();
    }

    void ResourceManager::PrintResourceList() const
    {
        std::cout << "\n=== ResourceManager: Loaded Resources ===" << std::endl;

        std::cout << "\nModels (" << m_models.size() << "):" << std::endl;
        auto modelPaths = GetAllModelPaths();
        for (const auto& path : modelPaths)
        {
            std::cout << "  " << path << std::endl;
        }

        std::cout << "\nTextures (" << m_textures.size() + m_colorTextures.size() << "):" << std::endl;
        auto texturePaths = GetAllTexturePaths();
        for (const auto& path : texturePaths)
        {
            std::cout << "  " << path << std::endl;
        }
        for (const auto& [key, texture] : m_colorTextures)
        {
            auto nameIt = m_colorTextureNames.find(key);
            if (nameIt != m_colorTextureNames.end())
            {
                std::cout << "  " << nameIt->second << " (color texture)" << std::endl;
            }
        }

        std::cout << "\nShaders (" << m_shaders.size() << "):" << std::endl;
        auto shaderNames = GetAllShaderNames();
        for (const auto& name : shaderNames)
        {
            std::cout << "  " << name << std::endl;
        }

        std::cout << "==========================================" << std::endl;
    }

    void ResourceManager::ClearAll()
    {
        ClearModels();
        ClearTextures();
        ClearShaders();
        std::cout << "ResourceManager: Cleared all resources" << std::endl;
    }
}