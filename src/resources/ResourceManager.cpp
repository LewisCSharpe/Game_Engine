#include "ResourceManager.h"
#include "Model.h"
#include "Texture.h"
#include "Shader.h"
#include <iostream>
#include <functional>
#include <algorithm>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#include <limits.h>
#endif

namespace ENGINE
{
    ResourceManager::ResourceManager()
    {
        DiscoverAssetRoot();
    }

    ResourceManager& ResourceManager::GetInstance()
    {
        static ResourceManager instance;
        return instance;
    }

    void ResourceManager::SetAssetRoot(const std::string& path)
    {
        m_assetRoot = std::filesystem::path(path);
        // Make sure it ends with a separator
        if (!m_assetRoot.string().empty() &&
            m_assetRoot.string().back() != '/' &&
            m_assetRoot.string().back() != '\\') {
            m_assetRoot = m_assetRoot.string() + "/";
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
        // Normalize the input path first
        std::string normalizedPath = path;
        std::replace(normalizedPath.begin(), normalizedPath.end(), '\\', '/');

        // If path is already absolute, return normalized version
        if (std::filesystem::path(normalizedPath).is_absolute()) {
            return normalizedPath;
        }

        // Check if normalized path exists as-is
        if (std::filesystem::exists(normalizedPath)) {
            return std::filesystem::absolute(normalizedPath).string();
        }

        // Try with asset root
        if (!m_assetRoot.empty()) {
            std::filesystem::path fullPath = m_assetRoot / normalizedPath;
            if (std::filesystem::exists(fullPath)) {
                return std::filesystem::absolute(fullPath).string();
            }
        }

        // Try some common relative paths
        std::vector<std::filesystem::path> possiblePaths = {
            std::filesystem::path(".") / normalizedPath,
            std::filesystem::path("..") / normalizedPath,
            std::filesystem::path("../..") / normalizedPath,
            std::filesystem::path("../../..") / normalizedPath,
            std::filesystem::path("assets") / normalizedPath,
            std::filesystem::path("../assets") / normalizedPath,
            std::filesystem::path("../../assets") / normalizedPath
        };

        for (const auto& possiblePath : possiblePaths) {
            if (std::filesystem::exists(possiblePath)) {
                return std::filesystem::absolute(possiblePath).string();
            }
        }

        // Return normalized original path if nothing found
        std::cerr << "Warning: Could not resolve path: " << normalizedPath << std::endl;
        return normalizedPath;
    }

    void ResourceManager::DiscoverAssetRoot()
    {
        std::vector<std::filesystem::path> possibleRoots = {
            "./assets/",
            "../assets/",
            "../../assets/",
            "../../../assets/",
            "./Resources/",
            "../Resources/",
            "../../Resources/",
            "../../../Resources/"
        };

        // Get executable directory
        std::filesystem::path exeDir;
#ifdef _WIN32
        char buffer[MAX_PATH];
        GetModuleFileNameA(NULL, buffer, MAX_PATH);
        exeDir = std::filesystem::path(buffer).parent_path();
#else
        char buffer[PATH_MAX];
        ssize_t len = readlink("/proc/self/exe", buffer, sizeof(buffer) - 1);
        if (len != -1) {
            buffer[len] = '\0';
            exeDir = std::filesystem::path(buffer).parent_path();
        }
#endif

        if (!exeDir.empty()) {
            possibleRoots.push_back(exeDir / "assets");
            possibleRoots.push_back(exeDir / "Resources");
            possibleRoots.push_back(exeDir.parent_path() / "assets");
            possibleRoots.push_back(exeDir.parent_path() / "Resources");
        }

        // Check for asset directories
        for (const auto& root : possibleRoots) {
            if (std::filesystem::exists(root) &&
                std::filesystem::is_directory(root)) {
                m_assetRoot = std::filesystem::absolute(root);
                std::cout << "Discovered asset root: " << m_assetRoot.string() << std::endl;
                return;
            }
        }

        // Fallback to current directory
        m_assetRoot = std::filesystem::current_path();
        std::cout << "Warning: Using current directory as asset root: "
            << m_assetRoot.string() << std::endl;
    }

    std::shared_ptr<Model> ResourceManager::GetModel(const std::string& path)
    {
        std::string resolvedPath = ResolvePath(path);
        std::string storagePath = NormalizeStoragePath(resolvedPath);

        auto it = m_models.find(storagePath);
        if (it != m_models.end())
        {
            std::cout << "ResourceManager: Returning cached model: " << storagePath << std::endl;
            return it->second;
        }

        try
        {
            auto model = std::make_shared<Model>(resolvedPath);
            m_models[storagePath] = model;
            std::cout << "ResourceManager: Loaded new model: " << storagePath << std::endl;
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
            std::cout << "ResourceManager: Returning cached texture: " << storagePath << std::endl;
            return it->second;
        }

        try
        {
            auto texture = std::make_shared<Texture>(resolvedPath);
            m_textures[storagePath] = texture;
            std::cout << "ResourceManager: Loaded new texture: " << storagePath << std::endl;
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

        std::cout << "ResourceManager: Created and cached color texture: ("
            << color.r << ", " << color.g << ", " << color.b << ", " << color.a
            << ")" << std::endl;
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

        std::cout << "\nShaders (" << m_shaders.size() << "):" << std::endl;
        auto shaderNames = GetAllShaderNames();
        for (const auto& name : shaderNames)
        {
            std::cout << "  " << name << std::endl;
        }

        std::cout << "==========================================" << std::endl;
    }

    std::string ResourceManager::NormalizeStoragePath(const std::string& path) const
    {
        if (path.empty()) return path;

        std::string normalized = path;

        // Convert all backslashes to forward slashes
        std::replace(normalized.begin(), normalized.end(), '\\', '/');

        // Remove duplicate slashes
        for (size_t i = 1; i < normalized.length(); ++i) {
            if (normalized[i] == '/' && normalized[i - 1] == '/') {
                normalized.erase(i, 1);
                --i;
            }
        }

        // Try to make path canonical (remove .. and .)
        try {
            std::filesystem::path canonicalPath = std::filesystem::canonical(normalized);
            normalized = canonicalPath.string();
            std::replace(normalized.begin(), normalized.end(), '\\', '/');
        }
        catch (...) {
            // If canonical fails, use absolute path
            try {
                std::filesystem::path absolutePath = std::filesystem::absolute(normalized);
                normalized = absolutePath.string();
                std::replace(normalized.begin(), normalized.end(), '\\', '/');
            }
            catch (...) {
                // Keep as-is if both fail
            }
        }

        return normalized;
    }

    void ResourceManager::ClearAll()
    {
        ClearModels();
        ClearTextures();
        ClearShaders();
        std::cout << "ResourceManager: Cleared all resources" << std::endl;
    }
}