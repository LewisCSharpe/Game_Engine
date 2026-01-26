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
    class Model;
    class Texture;
    class Shader;
    class Font;
    class Script;
    class Audio;

    /**
    * @brief Font data structure for caching font file data
    */
    struct FontData
    {
        std::string path;
        std::vector<unsigned char> data;
        
        FontData() = default;
        FontData(const std::string& fontPath, std::vector<unsigned char> fontData)
            : path(fontPath), data(std::move(fontData)) {}
    };

    /**
     * @brief Resource manager for caching and managing game resources
     * 
     * The engine uses shared OpenGL contexts between editor and game windows.
     * This allows most resources to be shared, but some are context specific:
     * 
     * Shared Resources (work across contexts):
     * - Shaders: Compiled shader programs are shared
     * - Textures: Texture data is shared 
     * - Models: Model data is shared
     * - Font Data: Cached font file data is shared
     * 
     * Context-Specific resources (must be recreated per context):
     * - VAOs : Must be invalidated and recreated when switiching contexts
     * - Font Textures: Font texture are context-specific and recreated per context
     */
    class ResourceManager
    {
    public:
        /**
         * @brief Get singleton instance
         */
        static ResourceManager& GetInstance();

        /**
         * @brief Delete copy constructor
         */
        ResourceManager(const ResourceManager&) = delete;
        /**
         * @brief Delete assignment operator
         */
        ResourceManager& operator=(const ResourceManager&) = delete;

        /**
         * @brief Set asset root path
         */
        void SetAssetRoot(const std::string& path);
        /**
         * @brief Get asset path from relative path
         */
        std::string GetAssetPath(const std::string& relativePath) const;
        /**
         * @brief Resolve path to absolute path
         */
        std::string ResolvePath(const std::string& path) const;

        /**
         * @brief Get model by path
         */
        std::shared_ptr<Model> GetModel(const std::string& path);
        /**
         * @brief Unload model
         */
        void UnloadModel(const std::string& path);
        /**
         * @brief Clear all models
         */
        void ClearModels();

        /**
         * @brief Check if model exists
         */
        bool HasModel(const std::string& path) const;
        /**
         * @brief Get all model paths
         */
        std::vector<std::string> GetAllModelPaths() const;
        /**
         * @brief Get model count
         */
        int GetModelCount() const { return m_models.size(); }

        /**
         * @brief Get texture by path
         */
        std::shared_ptr<Texture> GetTexture(const std::string& path);
        /**
         * @brief Create color texture
         */
        std::shared_ptr<Texture> CreateColorTexture(const glm::vec4& color);
        /**
         * @brief Unload texture
         */
        void UnloadTexture(const std::string& path);
        /**
         * @brief Clear all textures
         */
        void ClearTextures();

        /**
         * @brief Check if texture exists
         */
        bool HasTexture(const std::string& path) const;
        /**
         * @brief Get all texture paths
         */
        std::vector<std::string> GetAllTexturePaths() const;
        /**
         * @brief Get texture count
         */
        int GetTextureCount() const { return m_textures.size() + m_colorTextures.size(); }

        /**
         * @brief Get shader by name
         */
        std::shared_ptr<Shader> GetShader(const std::string& name);
        /**
         * @brief Register shader
         */
        void RegisterShader(const std::string& name, std::shared_ptr<Shader> shader);
        /**
         * @brief Unload shader
         */
        void UnloadShader(const std::string& name);
        /**
         * @brief Clear all shaders
         */
        void ClearShaders();

        /**
         * @brief Check if shader exists
         */
        bool HasShader(const std::string& name) const;
        /**
         * @brief Get all shader names
         */
        std::vector<std::string> GetAllShaderNames() const;
        /**
         * @brief Get shader count
         */
        int GetShaderCount() const { return m_shaders.size() + m_postProcessingShaders.size(); }
        
        /**
         * @brief Register post-processing shader
         */
        void RegisterPostProcessingShader(const std::string& name, std::shared_ptr<Shader> shader);
        /**
         * @brief Check if shader is post-processing shader
         */
        bool IsPostProcessingShader(const std::string& name) const;
        /**
         * @brief Get all post-processing shader names
         */
        std::vector<std::string> GetPostProcessingShaderNames() const;
        /**
         * @brief Get all regular shader names
         */
        std::vector<std::string> GetRegularShaderNames() const;

        /**
         * @brief Cache font file data
         */
        void CacheFontData(const std::string& path, const std::vector<unsigned char>& fontData);
        /**
         * @brief Check if font data is cached
         */
        bool HasFontData(const std::string& path) const;
        /**
         * @brief Get cached font data
         */
        FontData GetFontData(const std::string& path) const;
        /**
         * @brief Clear font data cache
         */
        void ClearFontData();

        /**
         * @brief Get font by path and size
         */
        std::shared_ptr<Font> GetFont(const std::string& path, unsigned int fontSize = 48);
        /**
         * @brief Unload font
         */
        void UnloadFont(const std::string& path, unsigned int fontSize);
        /**
         * @brief Clear all fonts
         */
        void ClearFonts();
        /**
         * @brief Cleanup unused fonts
         */
        void CleanupUnusedFonts();

        /**
         * @brief Check if font exists
         */
        bool HasFont(const std::string& path, unsigned int fontSize) const;
        /**
         * @brief Get all font paths
         */
        std::vector<std::string> GetAllFontPaths() const;
        /**
         * @brief Get available font files
         */
        std::vector<std::string> GetAvailableFontFiles() const;
        /**
         * @brief Get font data count
         */
        int GetFontDataCount() const { return m_fontDataCache.size(); }
        /**
         * @brief Get font count
         */
        int GetFontCount() const { return m_fonts.size(); }

        /**
         * @brief Register script
         */
        void RegisterScript(const std::string& name, std::shared_ptr<Script> script);
        /**
         * @brief Get script by name
         */
        std::shared_ptr<Script> GetScript(const std::string& name);
        /**
         * @brief Check if script exists
         */
        bool HasScript(const std::string& name) const;
        /**
         * @brief Get all script names
         */
        std::vector<std::string> GetAllScriptNames() const;
        /**
         * @brief Get script count
         */
        int GetScriptCount() const { return m_scripts.size(); }
        
        /**
         * @brief Get all scene paths
         */
        std::vector<std::string> GetAllScenePaths() const;
        /**
         * @brief Get scene count
         */
        int GetSceneCount() const { return m_scenePaths.size(); }
        /**
         * @brief Add scene path
         */
        void AddScenePath(const std::string& scenePath);
        /**
         * @brief Refresh scene paths from directory
         */
        void RefreshScenePaths();

        /**
         * @brief Get audio by path
         */
        std::shared_ptr<Audio> GetAudio(const std::string& path);
        /**
         * @brief Unload audio
         */
        void UnloadAudio(const std::string& path);
        /**
         * @brief Clear all audio
         */
        void ClearAudio();

        /**
         * @brief Check if audio exists
         */
        bool HasAudio(const std::string& path) const;
        /**
         * @brief Get all audio paths
         */
        std::vector<std::string> GetAllAudioPaths() const;
        /**
         * @brief Get audio count
         */
        int GetAudioCount() const { return m_audio.size(); }

        /**
         * @brief Print resource list
         */
        void PrintResourceList() const;

        /**
         * @brief Clear all resources
         */
        void ClearAll();

    private:
        ResourceManager();
        ~ResourceManager() = default;

        /**
         * @brief Generate key for color textures
         */
        size_t GenerateColorKey(const glm::vec4& color) const;

        /**
         * @brief Generate color texture name
         */
        std::string GenerateColorTextureName(const glm::vec4& color) const;

        /**
         * @brief Generate font key
         */
        std::string GenerateFontKey(const std::string& path, unsigned int fontSize) const;

        /**
         * @brief Normalize storage path
         */
        std::string NormalizeStoragePath(const std::string& path) const;

        std::unordered_map<std::string, std::shared_ptr<Model>> m_models;
        std::unordered_map<std::string, std::shared_ptr<Texture>> m_textures;
        std::unordered_map<std::string, std::shared_ptr<Shader>> m_shaders;  
        std::unordered_map<std::string, std::shared_ptr<Shader>> m_postProcessingShaders;  
        std::unordered_map<std::string, FontData> m_fontDataCache; 
        std::unordered_map<std::string, std::shared_ptr<Font>> m_fonts;  
        std::unordered_map<size_t, std::shared_ptr<Texture>> m_colorTextures;
        std::unordered_map<std::string, std::shared_ptr<Script>> m_scripts;  
        std::unordered_map<std::string, std::shared_ptr<Audio>> m_audio; 
        std::vector<std::string> m_scenePaths;  

        // Color to name mapping for better debugging
        std::unordered_map<size_t, std::string> m_colorTextureNames;

        // Asset root path
        std::filesystem::path m_assetRoot;
        
        // Allow ResourceLoader to access scene paths
        friend class ResourceLoader;
    };
}