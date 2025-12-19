#pragma once

#include "ResourceManager.h"
#include <string>
#include <vector>
#include <filesystem>

namespace ENGINE
{
    /**
     * @brief Helper class for loading and managing resource files
     */
    class ResourceLoader
    {
    public:
        static ResourceLoader& GetInstance();

        // Delete copy constructor and assignment operator
        ResourceLoader(const ResourceLoader&) = delete;
        ResourceLoader& operator=(const ResourceLoader&) = delete;

        // Load all resources from a directory
        void LoadAllResources(const std::string& basePath = "./Resources");

        // Load specific resource types
        void LoadModels(const std::string& modelsPath);
        void LoadTextures(const std::string& texturesPath);
        void LoadShaders(const std::string& shadersPath);

        // Get lists of loaded resources
        const std::vector<std::string>& GetLoadedModels() const { return m_loadedModels; }
        const std::vector<std::string>& GetLoadedTextures() const { return m_loadedTextures; }
        const std::vector<std::string>& GetLoadedShaders() const { return m_loadedShaders; }

        // Clear all loaded resource lists
        void ClearLists();

    private:
        ResourceLoader() = default;
        ~ResourceLoader() = default;

        // Helper methods
        void FindAllFiles(const std::filesystem::path& directory,
            const std::vector<std::string>& extensions,
            std::vector<std::string>& result);

        std::vector<std::string> m_loadedModels;
        std::vector<std::string> m_loadedTextures;
        std::vector<std::string> m_loadedShaders;
    };
}
