#pragma once

#include <memory>
#include <unordered_map>
#include <string>
#include <glm/glm.hpp>


namespace ENGINE
{
    // Forward declarations
    class Model;
    class Texture;
    class Shader;

    /**
     * @brief Resource manager for caching and managing game resources
     */
    class ResourceManager
    {
    public:
        static ResourceManager& GetInstance();

        // Delete copy constructor and assignment operator
        ResourceManager(const ResourceManager&) = delete;
        ResourceManager& operator=(const ResourceManager&) = delete;

        // Model management
        std::shared_ptr<Model> GetModel(const std::string& path);
        void UnloadModel(const std::string& path);
        void ClearModels();

        // Texture management
        std::shared_ptr<Texture> GetTexture(const std::string& path);
        std::shared_ptr<Texture> CreateColorTexture(const glm::vec4& color);
        void UnloadTexture(const std::string& path);
        void ClearTextures();

        // Shader management
        std::shared_ptr<Shader> GetShader(const std::string& name);
        void RegisterShader(const std::string& name, std::shared_ptr<Shader> shader);
        void UnloadShader(const std::string& name);
        void ClearShaders();

        // Cleanup
        void ClearAll();

    private:
        ResourceManager() = default;
        ~ResourceManager() = default;

        // Helper to generate a key for color textures
        size_t GenerateColorKey(const glm::vec4& color) const;

        std::unordered_map<std::string, std::shared_ptr<Model>> m_models;
        std::unordered_map<std::string, std::shared_ptr<Texture>> m_textures;
        std::unordered_map<std::string, std::shared_ptr<Shader>> m_shaders;
        std::unordered_map<size_t, std::shared_ptr<Texture>> m_colorTextures;
    };
}