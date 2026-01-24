#include "ResourceManager.h"
#include "ResourceLoader.h"
#include "Model.h"
#include "Texture.h"
#include "Shader.h"
#include "Font.h"
#include "Script.h"
#include "Audio.h"
#include <iostream>
#include <functional>
#include <algorithm>
#include <sstream>
#include <filesystem>
#include <cctype>

namespace fs = std::filesystem;

namespace ENGINE
{
    ResourceManager::ResourceManager()
    {
        // Hardcode asset root path - assets directory is at project root
        // CMake copies assets to output directory, so use relative path
        m_assetRoot = std::filesystem::path("assets");
        // Convert to absolute path if it exists, otherwise keep relative
        if (std::filesystem::exists(m_assetRoot)) {
            m_assetRoot = std::filesystem::absolute(m_assetRoot);
        }
        std::cout << "Asset root set to: " << m_assetRoot.string() << std::endl;
    }

    ResourceManager& ResourceManager::GetInstance()
    {
        static ResourceManager instance;
        return instance;
    }

    void ResourceManager::SetAssetRoot(const std::string& path)
    {
        m_assetRoot = std::filesystem::path(path);
        // Convert to absolute path if it exists
        if (std::filesystem::exists(m_assetRoot)) {
            m_assetRoot = std::filesystem::absolute(m_assetRoot);
        }
        std::cout << "Asset root set to: " << m_assetRoot.string() << std::endl;
    }

    std::string ResourceManager::GetAssetPath(const std::string& relativePath) const
    {
        if (m_assetRoot.empty()) {
            return relativePath;
        }

        std::filesystem::path fullPath = m_assetRoot / relativePath;
        return fullPath.string();
    }

    std::string ResourceManager::ResolvePath(const std::string& path) const
    {
        // Use filesystem::path to handle path operations
        std::filesystem::path fsPath(path);

        // If path is already absolute, return it
        if (fsPath.is_absolute()) {
            if (std::filesystem::exists(fsPath)) {
                return std::filesystem::absolute(fsPath).string();
            }
            return fsPath.string();
        }

        // Strip "assets\" or "assets/" prefix if present (paths may come with this prefix)
        std::string pathStr = path;
        std::string relativePath = pathStr;
        if (pathStr.find("assets\\") == 0 || pathStr.find("assets/") == 0) {
            relativePath = pathStr.substr(7); // Remove "assets\" or "assets/"
        }
        // If path is exactly "assets", return asset root directly
        else if (pathStr == "assets")
        {
            if (!m_assetRoot.empty() && std::filesystem::exists(m_assetRoot))
            {
                return std::filesystem::absolute(m_assetRoot).string();
            }
        }

        // Try with asset root (definitive asset path)
        if (!m_assetRoot.empty()) {
            std::filesystem::path fullPath = m_assetRoot / relativePath;
            if (std::filesystem::exists(fullPath)) {
                return std::filesystem::absolute(fullPath).string();
            }
        }

        // If not found, return the path as-is
        std::cerr << "Warning: Could not resolve path: " << path << std::endl;
        return path;
    }


    std::shared_ptr<Model> ResourceManager::GetModel(const std::string& path)
    {
        std::string resolvedPath = ResolvePath(path);
        std::string storagePath = NormalizeStoragePath(resolvedPath);

        auto it = m_models.find(storagePath);
        if (it != m_models.end())
        {
            return it->second;
        }

        try
        {
            auto model = std::make_shared<Model>(resolvedPath);
            m_models[storagePath] = model;
            std::cout << "ResourceManager: Loaded model: " << fs::path(storagePath).filename().string() << std::endl;
            return model;
        }
        catch (const std::exception& e)
        {
            std::cerr << "ResourceManager: Failed to load model: " << resolvedPath
                << " (normalized: " << storagePath << ")"
                << " - " << e.what() << std::endl;
            return nullptr;
        }
    }

    bool ResourceManager::HasModel(const std::string& path) const
    {
        std::string resolvedPath = ResolvePath(path);
        return m_models.find(resolvedPath) != m_models.end();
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
        std::string resolvedPath = ResolvePath(path);
        m_models.erase(resolvedPath);
    }

    void ResourceManager::ClearModels()
    {
        m_models.clear();
    }

    std::shared_ptr<Texture> ResourceManager::GetTexture(const std::string& path)
    {
        std::string resolvedPath = ResolvePath(path);
        std::string storagePath = NormalizeStoragePath(resolvedPath);

        auto it = m_textures.find(storagePath);
        if (it != m_textures.end())
        {
            return it->second;
        }

        try
        {
            auto texture = std::make_shared<Texture>(resolvedPath);
            m_textures[storagePath] = texture;
            std::cout << "ResourceManager: Loaded texture: " << fs::path(storagePath).filename().string() << std::endl;
            return texture;
        }
        catch (const std::exception& e)
        {
            std::cerr << "ResourceManager: Failed to load texture: " << resolvedPath
                << " (normalized: " << storagePath << ")"
                << " - " << e.what() << std::endl;
            return nullptr;
        }
    }

    bool ResourceManager::HasTexture(const std::string& path) const
    {
        std::string resolvedPath = ResolvePath(path);
        return m_textures.find(resolvedPath) != m_textures.end();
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

        // Color textures are cached silently (no output needed)
        return texture;
    }

    void ResourceManager::UnloadTexture(const std::string& path)
    {
        std::string resolvedPath = ResolvePath(path);
        m_textures.erase(resolvedPath);
    }

    void ResourceManager::ClearTextures()
    {
        m_textures.clear();
        m_colorTextures.clear();
        m_colorTextureNames.clear();
    }

    std::shared_ptr<Shader> ResourceManager::GetShader(const std::string& name)
    {
        // Check regular shaders first
        auto it = m_shaders.find(name);
        if (it != m_shaders.end())
        {
            return it->second;
        }

        // Check post-processing shaders
        auto postIt = m_postProcessingShaders.find(name);
        if (postIt != m_postProcessingShaders.end())
        {
            return postIt->second;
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
        // Shader registration is silent (output happens during discovery)
    }

    void ResourceManager::RegisterPostProcessingShader(const std::string& name, std::shared_ptr<Shader> shader)
    {
        m_postProcessingShaders[name] = shader;
        // Post-processing shader registration is silent (output happens during discovery)
    }

    bool ResourceManager::IsPostProcessingShader(const std::string& name) const
    {
        return m_postProcessingShaders.find(name) != m_postProcessingShaders.end();
    }

    std::vector<std::string> ResourceManager::GetPostProcessingShaderNames() const
    {
        std::vector<std::string> names;
        for (const auto& pair : m_postProcessingShaders)
        {
            names.push_back(pair.first);
        }
        std::sort(names.begin(), names.end());
        return names;
    }

    std::vector<std::string> ResourceManager::GetRegularShaderNames() const
    {
        std::vector<std::string> names;
        for (const auto& pair : m_shaders)
        {
            names.push_back(pair.first);
        }
        std::sort(names.begin(), names.end());
        return names;
    }

    void ResourceManager::UnloadShader(const std::string& name)
    {
        m_shaders.erase(name);
        m_postProcessingShaders.erase(name);
    }

    void ResourceManager::ClearShaders()
    {
        m_shaders.clear();
        m_postProcessingShaders.clear();
    }

    std::string ResourceManager::GenerateFontKey(const std::string& path, unsigned int fontSize) const
    {
        std::string storagePath = NormalizeStoragePath(path);
        std::ostringstream key;
        key << storagePath << ":" << fontSize;
        return key.str();
    }

    void ResourceManager::CacheFontData(const std::string& path, const std::vector<unsigned char>& fontData)
    {
        std::string storagePath = NormalizeStoragePath(path);
        m_fontDataCache[storagePath] = FontData(storagePath, fontData);
        // Font data caching is silent (output happens during discovery)
    }

    bool ResourceManager::HasFontData(const std::string& path) const
    {
        std::string storagePath = NormalizeStoragePath(path);
        return m_fontDataCache.find(storagePath) != m_fontDataCache.end();
    }

    FontData ResourceManager::GetFontData(const std::string& path) const
    {
        std::string storagePath = NormalizeStoragePath(path);
        auto it = m_fontDataCache.find(storagePath);
        if (it != m_fontDataCache.end())
        {
            return it->second;
        }
        return FontData(); // Return empty FontData if not found
    }

    void ResourceManager::ClearFontData()
    {
        m_fontDataCache.clear();
    }

    std::shared_ptr<Font> ResourceManager::GetFont(const std::string& path, unsigned int fontSize)
    {
        std::string fontKey = GenerateFontKey(path, fontSize);

        // Check if font with textures is already cached
        auto it = m_fonts.find(fontKey);
        if (it != m_fonts.end())
        {
            // Don't spam console - fonts are cached and reused efficiently
            return it->second;
        }

        try
        {
            auto font = std::make_shared<Font>();
            
            // Try to use cached font data first (faster, no file I/O)
            std::string storagePath = NormalizeStoragePath(path);
            auto fontDataIt = m_fontDataCache.find(storagePath);
            if (fontDataIt != m_fontDataCache.end())
            {
                // Use cached font data to generate textures on-demand
                if (!font->LoadFromData(fontDataIt->second.path, fontDataIt->second.data, fontSize))
                {
                    std::cerr << "ResourceManager: Failed to load font from cached data: " << path << " (size: " << fontSize << ")" << std::endl;
                    return nullptr;
                }
            }
            else
            {
                // Fallback to loading from file if not cached
                if (!font->Load(path, fontSize))
                {
                    std::cerr << "ResourceManager: Failed to load font: " << path << " (size: " << fontSize << ")" << std::endl;
                    return nullptr;
                }
            }

            m_fonts[fontKey] = font;
            // Font texture generation is silent (happens on-demand)
            return font;
        }
        catch (const std::exception& e)
        {
            std::cerr << "ResourceManager: Failed to load font: " << path
                << " (size: " << fontSize << ")"
                << " - " << e.what() << std::endl;
            return nullptr;
        }
    }

    bool ResourceManager::HasFont(const std::string& path, unsigned int fontSize) const
    {
        std::string fontKey = GenerateFontKey(path, fontSize);
        return m_fonts.find(fontKey) != m_fonts.end();
    }

    std::vector<std::string> ResourceManager::GetAllFontPaths() const
    {
        std::vector<std::string> paths;
        // Return cached font data paths (the source files)
        for (const auto& pair : m_fontDataCache)
        {
            paths.push_back(pair.first);
        }
        std::sort(paths.begin(), paths.end());
        return paths;
    }

    std::vector<std::string> ResourceManager::GetAvailableFontFiles() const
    {
        std::vector<std::string> fontFiles;
        
        // Get fonts directory path
        std::string fontsPath = GetAssetPath("fonts");
        fs::path fontsFsPath(fontsPath);
        
        if (!fs::exists(fontsFsPath) || !fs::is_directory(fontsFsPath))
        {
            return fontFiles;
        }
        
        // Find all .ttf and .otf files recursively
        std::vector<std::string> extensions = { ".ttf", ".otf" };
        for (const auto& entry : fs::recursive_directory_iterator(fontsFsPath))
        {
            if (fs::is_regular_file(entry))
            {
                std::string filePath = entry.path().string();
                std::string extension = fs::path(filePath).extension().string();
                
                // Convert to lowercase for case-insensitive comparison
                std::transform(extension.begin(), extension.end(), extension.begin(),
                    [](unsigned char c) { return std::tolower(c); });
                
                if (std::find(extensions.begin(), extensions.end(), extension) != extensions.end())
                {
                    // Convert to relative path from asset root
                    std::string relativePath = fs::relative(filePath, m_assetRoot).string();
                    // Normalize path separators to forward slashes
                    std::replace(relativePath.begin(), relativePath.end(), '\\', '/');
                    fontFiles.push_back(relativePath);
                }
            }
        }
        
        std::sort(fontFiles.begin(), fontFiles.end());
        return fontFiles;
    }

    void ResourceManager::UnloadFont(const std::string& path, unsigned int fontSize)
    {
        std::string fontKey = GenerateFontKey(path, fontSize);
        m_fonts.erase(fontKey);
    }

    void ResourceManager::ClearFonts()
    {
        m_fonts.clear();
    }

    void ResourceManager::CleanupUnusedFonts()
    {
        // Remove fonts that are only referenced by ResourceManager (use_count == 1)
        // This means no components are using them anymore
        auto it = m_fonts.begin();
        while (it != m_fonts.end())
        {
            // use_count() includes our own reference, so if it's 1, only we have it
            if (it->second.use_count() == 1)
            {
                // Font will be destroyed when removed from map, which will clean up textures
                // and font data
                it = m_fonts.erase(it);
            }
            else
            {
                ++it;
            }
        }
    }

    void ResourceManager::PrintResourceList() const
    {
        std::cout << "\n=== ResourceManager: Loaded Resources ===" << std::endl;
        std::cout << "Asset Root: " << m_assetRoot.string() << std::endl;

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

        std::cout << "\nShaders (" << m_shaders.size() << " regular, " << m_postProcessingShaders.size() << " post-processing):" << std::endl;
        auto regularShaderNames = GetRegularShaderNames();
        for (const auto& name : regularShaderNames)
        {
            std::cout << "  " << name << " (regular)" << std::endl;
        }
        auto postProcessingShaderNames = GetPostProcessingShaderNames();
        for (const auto& name : postProcessingShaderNames)
        {
            std::cout << "  " << name << " (post-processing)" << std::endl;
        }

        std::cout << "\nFont Data (" << m_fontDataCache.size() << " cached):" << std::endl;
        auto fontPaths = GetAllFontPaths();
        for (const auto& path : fontPaths)
        {
            std::cout << "  " << path << std::endl;
        }

        std::cout << "\nAudio (" << m_audio.size() << "):" << std::endl;
        auto audioPaths = GetAllAudioPaths();
        for (const auto& path : audioPaths)
        {
            std::cout << "  " << path << std::endl;
        }

        std::cout << "==========================================" << std::endl;
        std::cout << "          Resource Loading End" << std::endl;
        std::cout << "==========================================" << std::endl;
    }

    void ResourceManager::RegisterScript(const std::string& name, std::shared_ptr<Script> script)
    {
        m_scripts[name] = script;
    }

    std::shared_ptr<Script> ResourceManager::GetScript(const std::string& name)
    {
        auto it = m_scripts.find(name);
        if (it != m_scripts.end())
        {
            return it->second;
        }
        return nullptr;
    }

    bool ResourceManager::HasScript(const std::string& name) const
    {
        return m_scripts.find(name) != m_scripts.end();
    }

    std::vector<std::string> ResourceManager::GetAllScriptNames() const
    {
        std::vector<std::string> names;
        names.reserve(m_scripts.size());
        for (const auto& pair : m_scripts)
        {
            names.push_back(pair.first);
        }
        std::sort(names.begin(), names.end());
        return names;
    }

    std::vector<std::string> ResourceManager::GetAllScenePaths() const
    {
        return m_scenePaths;
    }

    void ResourceManager::AddScenePath(const std::string& scenePath)
    {
        // All scenes are in assets/scenes folder, so normalize to "scenes/SceneName.scene" format
        std::string normalizedPath = scenePath;
        
        // Normalize path separators
        std::replace(normalizedPath.begin(), normalizedPath.end(), '\\', '/');
        
        // Extract filename if path contains directory info
        std::filesystem::path pathObj(normalizedPath);
        std::string filename = pathObj.filename().string();
        
        // Ensure it has .scene extension
        if (filename.find(".scene") == std::string::npos)
        {
            filename += ".scene";
        }
        
        // Store in simple format: "scenes/SceneName.scene"
        normalizedPath = "scenes/" + filename;
        
        // Check if path already exists
        for (const auto& existing : m_scenePaths)
        {
            if (existing == normalizedPath)
            {
                return;  // Already exists
            }
        }
        
        // Add the normalized path and sort
        m_scenePaths.push_back(normalizedPath);
        std::sort(m_scenePaths.begin(), m_scenePaths.end());
        // Scene path addition is silent
    }

    void ResourceManager::RefreshScenePaths()
    {
        // Clear existing scene paths
        m_scenePaths.clear();
        
        // Re-discover scene files using ResourceLoader
        auto& resourceLoader = ResourceLoader::GetInstance();
        std::string scenesPath = GetAssetPath("scenes");
        resourceLoader.LoadScenes(scenesPath);
        
        std::cout << "ResourceManager: Refreshed scene paths, found " << m_scenePaths.size() << " scenes" << std::endl;
    }

    std::string ResourceManager::NormalizeStoragePath(const std::string& path) const
    {
        if (path.empty()) return path;

        // Use filesystem::path to handle path normalization
        std::filesystem::path fsPath(path);

        // Try to make path canonical (remove .. and .)
        // Only call canonical if the path exists to avoid exceptions
        try {
            if (std::filesystem::exists(fsPath)) {
                std::filesystem::path canonicalPath = std::filesystem::canonical(fsPath);
                return canonicalPath.string();
            }
            else
            {
                // Path doesn't exist, try absolute path instead
                std::filesystem::path absolutePath = std::filesystem::absolute(fsPath);
                return absolutePath.string();
            }
        }
        catch (const std::filesystem::filesystem_error&)
        {
            // If filesystem operations fail, use absolute path
            try
            {
                std::filesystem::path absolutePath = std::filesystem::absolute(fsPath);
                return absolutePath.string();
            }
            catch (const std::filesystem::filesystem_error&)
            {
                // Keep as-is if both fail
                return fsPath.string();
            }
        }
    }

    std::shared_ptr<Audio> ResourceManager::GetAudio(const std::string& path)
    {
        std::string resolvedPath = ResolvePath(path);
        std::string storagePath = NormalizeStoragePath(resolvedPath);

        auto it = m_audio.find(storagePath);
        if (it != m_audio.end())
        {
            return it->second;
        }

        try
        {
            auto audio = std::make_shared<Audio>(resolvedPath);
            m_audio[storagePath] = audio;
            std::cout << "ResourceManager: Loaded audio: " << fs::path(storagePath).filename().string() << std::endl;
            return audio;
        }
        catch (const std::exception& e)
        {
            std::cerr << "ResourceManager: Failed to load audio: " << resolvedPath
                << " (normalized: " << storagePath << ")"
                << " - " << e.what() << std::endl;
            return nullptr;
        }
    }

    bool ResourceManager::HasAudio(const std::string& path) const
    {
        std::string resolvedPath = ResolvePath(path);
        std::string storagePath = NormalizeStoragePath(resolvedPath);
        return m_audio.find(storagePath) != m_audio.end();
    }

    std::vector<std::string> ResourceManager::GetAllAudioPaths() const
    {
        std::vector<std::string> paths;
        for (const auto& pair : m_audio)
        {
            paths.push_back(pair.first);
        }
        std::sort(paths.begin(), paths.end());
        return paths;
    }

    void ResourceManager::UnloadAudio(const std::string& path)
    {
        std::string resolvedPath = ResolvePath(path);
        std::string storagePath = NormalizeStoragePath(resolvedPath);
        m_audio.erase(storagePath);
    }

    void ResourceManager::ClearAudio()
    {
        m_audio.clear();
    }

    void ResourceManager::ClearAll()
    {
        ClearModels();
        ClearTextures();
        ClearShaders();
        ClearFonts();
        ClearFontData();
        ClearAudio();
        m_scripts.clear();
        m_scenePaths.clear();
        std::cout << "ResourceManager: Cleared all resources" << std::endl;
    }
}