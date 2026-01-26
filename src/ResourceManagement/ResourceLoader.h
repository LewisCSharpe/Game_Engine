#pragma once

#include "ResourceManager.h"
#include <string>
#include <vector>
#include <filesystem>

namespace ENGINE
{
    /**
     * @brief Helper class for discovering and loading resource files
     */
    class ResourceLoader
    {
    public:
        /**
         * @brief Get singleton instance
         */
        static ResourceLoader& GetInstance();

        /**
         * @brief Delete copy constructor
         */
        ResourceLoader(const ResourceLoader&) = delete;
        /**
         * @brief Delete assignment operator
         */
        ResourceLoader& operator=(const ResourceLoader&) = delete;

        /**
         * @brief Discover and load all resources from directory
         */
        void LoadAllResources(const std::string& basePath = "assets");

        /**
         * @brief Load models from directory
         */
        void LoadModels(const std::string& modelsPath);
        /**
         * @brief Load textures from directory
         */
        void LoadTextures(const std::string& texturesPath);
        /**
         * @brief Load shaders from directory
         */
        void LoadShaders(const std::string& shadersPath);
        /**
         * @brief Load post-processing shaders from directory
         */
        void LoadPostProcessingShaders(const std::string& postProcessingShadersPath);
        /**
         * @brief Load fonts from directory
         */
        void LoadFonts(const std::string& fontsPath);
        /**
         * @brief Load scenes from directory
         */
        void LoadScenes(const std::string& scenesPath);
        /**
         * @brief Load audio files from directory
         */
        void LoadAudio(const std::string& audioPath);

        /**
         * @brief Get loaded model count
         */
        int GetLoadedModelCount() const { return m_modelCount; }
        /**
         * @brief Get loaded texture count
         */
        int GetLoadedTextureCount() const { return m_textureCount; }
        /**
         * @brief Get loaded shader count
         */
        int GetLoadedShaderCount() const { return m_shaderCount; }
        /**
         * @brief Get loaded font count
         */
        int GetLoadedFontCount() const { return m_fontCount; }
        /**
         * @brief Get loaded audio count
         */
        int GetLoadedAudioCount() const { return m_audioCount; }

        /**
         * @brief Clear statistics
         */
        void ClearStats();

    private:
        ResourceLoader() = default;
        ~ResourceLoader() = default;

        /**
         * @brief Find files with specified extensions
         */
        std::vector<std::string> FindFiles(const std::filesystem::path& directory, const std::vector<std::string>& extensions);
        /**
         * @brief Find files non-recursively
         */
        std::vector<std::string> FindFilesNonRecursive(const std::filesystem::path& directory, const std::vector<std::string>& extensions);
        /**
         * @brief Try to load shader pair
         */
        bool TryLoadShaderPair(const std::string& vsPath, bool isPostProcessing = false);

        int m_modelCount = 0;
        int m_textureCount = 0;
        int m_shaderCount = 0;
        int m_fontCount = 0;
        int m_audioCount = 0;
    };
}
