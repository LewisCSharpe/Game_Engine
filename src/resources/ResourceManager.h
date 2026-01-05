#pragma once

#include <memory>
#include <unordered_map>
#include <unordered_set>
#include <string>
#include <vector>
#include <filesystem>
#include <glm/glm.hpp>

namespace ENGINE
{
    // Forward declarations
    class Model;
    class Texture;
    class Shader;

    /**
     * @brief Resource manager for caching and managing game resources
     * Single source of truth for all loaded resources
     */
    class ResourceManager
    {
    public:
        static ResourceManager& GetInstance();

        // Delete copy constructor and assignment operator
        ResourceManager(const ResourceManager&) = delete;
        ResourceManager& operator=(const ResourceManager&) = delete;

        // Asset path management
        void SetAssetRoot(const std::string& path);
        std::string GetAssetPath(const std::string& relativePath) const;
        std::string ResolvePath(const std::string& path) const;
        void DiscoverAssetRoot();

        // Model management
        std::shared_ptr<Model> GetModel(const std::string& path);
        void UnloadModel(const std::string& path);
        void ClearModels();

        // Model queries
        bool HasModel(const std::string& path) const;
        std::vector<std::string> GetAllModelPaths() const;
        int GetModelCount() const { return m_models.size(); }

        // Texture management
        std::shared_ptr<Texture> GetTexture(const std::string& path);
        std::shared_ptr<Texture> CreateColorTexture(const glm::vec4& color);
        void UnloadTexture(const std::string& path);
        void ClearTextures();

        // Texture queries
        bool HasTexture(const std::string& path) const;
        std::vector<std::string> GetAllTexturePaths() const;
        int GetTextureCount() const { return m_textures.size() + m_colorTextures.size(); }

        // Shader management
        std::shared_ptr<Shader> GetShader(const std::string& name);
        void RegisterShader(const std::string& name, std::shared_ptr<Shader> shader);
        void UnloadShader(const std::string& name);
        void ClearShaders();

        // Shader queries
        bool HasShader(const std::string& name) const;
        std::vector<std::string> GetAllShaderNames() const;
        int GetShaderCount() const { return m_shaders.size(); }

        // Resource queries
        void PrintResourceList() const;

        // Cleanup
        void ClearAll();

    private:
        ResourceManager();
        ~ResourceManager() = default;

        // Helper to generate a key for color textures
        size_t GenerateColorKey(const glm::vec4& color) const;

        // Color texture helper
        std::string GenerateColorTextureName(const glm::vec4& color) const;

        std::string NormalizeStoragePath(const std::string& path) const;

        // Resource storage - SINGLE SOURCE OF TRUTH
        std::unordered_map<std::string, std::shared_ptr<Model>> m_models;
        std::unordered_map<std::string, std::shared_ptr<Texture>> m_textures;
        std::unordered_map<std::string, std::shared_ptr<Shader>> m_shaders;
        std::unordered_map<size_t, std::shared_ptr<Texture>> m_colorTextures;

        // Color to name mapping for better debugging
        std::unordered_map<size_t, std::string> m_colorTextureNames;

        // Asset root path
        std::filesystem::path m_assetRoot;
    };
}