#pragma once

#include "ResourceManager.h"
#include <string>
#include <vector>
#include <filesystem>

namespace ENGINE
{
    /**
     * @brief Helper class for discovering and loading resource files
     * Doesn't store resources - just finds files and loads them into ResourceManager
     */
    class ResourceLoader
    {
    public:
        static ResourceLoader& GetInstance();

        // Delete copy constructor and assignment operator
        ResourceLoader(const ResourceLoader&) = delete;
        ResourceLoader& operator=(const ResourceLoader&) = delete;

        // Discover and load all resources from a directory
        void LoadAllResources(const std::string& basePath = "assets");

        // Load specific resource types
        void LoadModels(const std::string& modelsPath);
        void LoadTextures(const std::string& texturesPath);
        void LoadShaders(const std::string& shadersPath);
        void LoadPostProcessingShaders(const std::string& postProcessingShadersPath);
        void LoadFonts(const std::string& fontsPath);
        void LoadScenes(const std::string& scenesPath);
        void LoadScripts(const std::string& scriptsPath);
        void LoadAudio(const std::string& audioPath);

        // Stats
        int GetLoadedModelCount() const { return m_modelCount; }
        int GetLoadedTextureCount() const { return m_textureCount; }
        int GetLoadedShaderCount() const { return m_shaderCount; }
        int GetLoadedFontCount() const { return m_fontCount; }
        int GetLoadedAudioCount() const { return m_audioCount; }

        // Clear stats (not resources - ResourceManager owns those)
        void ClearStats();

    private:
        ResourceLoader() = default;
        ~ResourceLoader() = default;

        // Helper methods
        std::vector<std::string> FindFiles(const std::filesystem::path& directory,
            const std::vector<std::string>& extensions);
        std::vector<std::string> FindFilesNonRecursive(const std::filesystem::path& directory,
            const std::vector<std::string>& extensions);
        bool TryLoadShaderPair(const std::string& vsPath, bool isPostProcessing = false);

        // Stats only - not storing resources
        int m_modelCount = 0;
        int m_textureCount = 0;
        int m_shaderCount = 0;
        int m_fontCount = 0;
        int m_audioCount = 0;
    };
}
