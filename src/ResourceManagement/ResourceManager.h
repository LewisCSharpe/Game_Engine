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
    class Font;
    class Script;
    class Audio;

    // Font data structure for caching font file data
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
     * Single source of truth for all loaded resources
     * 
     * RESOURCE LIFECYCLE AND CONTEXT SHARING:
     * 
     * The engine uses shared OpenGL contexts between editor and game windows.
     * This allows most resources to be shared, but some are context-specific:
     * 
     * SHARED RESOURCES (work across contexts):
     * - Shaders: Compiled shader programs are shared
     * - Textures: Texture data is shared (loaded from files)
     * - Models: Model data (meshes, vertices) is shared
     * - Font Data: Cached font file data is shared
     * 
     * CONTEXT-SPECIFIC RESOURCES (must be recreated per context):
     * - VAOs (Vertex Array Objects): Must be invalidated and recreated when switching contexts
     * - Font Textures: Font texture atlases are context-specific and recreated per context
     * - Framebuffers/RenderTextures: Must be recreated per context
     * 
     * MEMORY MANAGEMENT:
     * - Resources are reference-counted via shared_ptr
     * - Resources persist across context switches (shared resources)
     * - Context-specific resources are invalidated but not destroyed
     * - Resources are cleaned up when last reference is released
     * - No duplicate loading: Resources are cached and reused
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

        // Model management
        // NOTE: Model data (meshes, vertices) is shared across contexts
        // However, VAOs (Vertex Array Objects) are context-specific and must be invalidated
        // when switching contexts. Models handle VAO invalidation internally.
        std::shared_ptr<Model> GetModel(const std::string& path);
        void UnloadModel(const std::string& path);
        void ClearModels();

        // Model queries
        bool HasModel(const std::string& path) const;
        std::vector<std::string> GetAllModelPaths() const;
        int GetModelCount() const { return m_models.size(); }

        // Texture management
        // NOTE: Textures are shared across contexts (loaded from files)
        // Texture data persists when switching between editor and game contexts
        std::shared_ptr<Texture> GetTexture(const std::string& path);
        std::shared_ptr<Texture> CreateColorTexture(const glm::vec4& color);
        void UnloadTexture(const std::string& path);
        void ClearTextures();

        // Texture queries
        bool HasTexture(const std::string& path) const;
        std::vector<std::string> GetAllTexturePaths() const;
        int GetTextureCount() const { return m_textures.size() + m_colorTextures.size(); }

        // Shader management
        // NOTE: Shaders are shared across contexts
        // Compiled shader programs work in both editor and game contexts
        std::shared_ptr<Shader> GetShader(const std::string& name);
        void RegisterShader(const std::string& name, std::shared_ptr<Shader> shader);
        void UnloadShader(const std::string& name);
        void ClearShaders();

        // Shader queries
        bool HasShader(const std::string& name) const;
        std::vector<std::string> GetAllShaderNames() const;
        int GetShaderCount() const { return m_shaders.size() + m_postProcessingShaders.size(); }
        
        // Post-processing shader management
        void RegisterPostProcessingShader(const std::string& name, std::shared_ptr<Shader> shader);
        bool IsPostProcessingShader(const std::string& name) const;
        std::vector<std::string> GetPostProcessingShaderNames() const;
        std::vector<std::string> GetRegularShaderNames() const;

        // Font data management (caches font file data, not Font objects)
        // NOTE: Font data is shared across contexts - cached once, used everywhere
        void CacheFontData(const std::string& path, const std::vector<unsigned char>& fontData);
        bool HasFontData(const std::string& path) const;
        FontData GetFontData(const std::string& path) const;
        void ClearFontData();

        // Font management (generates textures on-demand from cached data)
        // NOTE: Font textures are context-specific - recreated per context
        // The font data is shared, but texture atlases are context-specific
        std::shared_ptr<Font> GetFont(const std::string& path, unsigned int fontSize = 48);
        void UnloadFont(const std::string& path, unsigned int fontSize);
        void ClearFonts();
        // Clean up fonts that are no longer referenced (only ResourceManager holds them)
        void CleanupUnusedFonts();

        // Font queries
        bool HasFont(const std::string& path, unsigned int fontSize) const;
        std::vector<std::string> GetAllFontPaths() const;
        // Get all available font files from assets/fonts directory (relative paths)
        std::vector<std::string> GetAvailableFontFiles() const;
        int GetFontDataCount() const { return m_fontDataCache.size(); }
        int GetFontCount() const { return m_fonts.size(); }

        // Script management
        // NOTE: Scripts are registered via ScriptRegistry, but ResourceManager provides
        // a unified interface for querying all resources including scripts
        void RegisterScript(const std::string& name, std::shared_ptr<Script> script);
        std::shared_ptr<Script> GetScript(const std::string& name);
        bool HasScript(const std::string& name) const;
        std::vector<std::string> GetAllScriptNames() const;
        int GetScriptCount() const { return m_scripts.size(); }
        
        // Scene file management
        std::vector<std::string> GetAllScenePaths() const;
        int GetSceneCount() const { return m_scenePaths.size(); }
        void AddScenePath(const std::string& scenePath);  // Add a scene path (e.g., after saving a new scene)
        void RefreshScenePaths();  // Re-discover scene files from assets/scenes directory

        // Audio management
        // NOTE: Audio files are shared across contexts
        std::shared_ptr<Audio> GetAudio(const std::string& path);
        void UnloadAudio(const std::string& path);
        void ClearAudio();

        // Audio queries
        bool HasAudio(const std::string& path) const;
        std::vector<std::string> GetAllAudioPaths() const;
        int GetAudioCount() const { return m_audio.size(); }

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

        // Font helper
        std::string GenerateFontKey(const std::string& path, unsigned int fontSize) const;

        std::string NormalizeStoragePath(const std::string& path) const;

        // Resource storage - SINGLE SOURCE OF TRUTH
        std::unordered_map<std::string, std::shared_ptr<Model>> m_models;
        std::unordered_map<std::string, std::shared_ptr<Texture>> m_textures;
        std::unordered_map<std::string, std::shared_ptr<Shader>> m_shaders;  // Regular shaders
        std::unordered_map<std::string, std::shared_ptr<Shader>> m_postProcessingShaders;  // Post-processing shaders
        std::unordered_map<std::string, FontData> m_fontDataCache;  // Cached font file data
        std::unordered_map<std::string, std::shared_ptr<Font>> m_fonts;  // Font objects with textures (generated on-demand)
        std::unordered_map<size_t, std::shared_ptr<Texture>> m_colorTextures;
        std::unordered_map<std::string, std::shared_ptr<Script>> m_scripts;  // Registered scripts
        std::unordered_map<std::string, std::shared_ptr<Audio>> m_audio;  // Audio files
        std::vector<std::string> m_scenePaths;  // Discovered scene file paths

        // Color to name mapping for better debugging
        std::unordered_map<size_t, std::string> m_colorTextureNames;

        // Asset root path
        std::filesystem::path m_assetRoot;
        
        // Allow ResourceLoader to access scene paths
        friend class ResourceLoader;
    };
}