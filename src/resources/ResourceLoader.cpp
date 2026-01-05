#include "ResourceLoader.h"
#include "Shader.h"
#include <iostream>
#include <algorithm>

namespace fs = std::filesystem;

namespace ENGINE
{
    ResourceLoader& ResourceLoader::GetInstance()
    {
        static ResourceLoader instance;
        return instance;
    }

    void ResourceLoader::LoadAllResources(const std::string& basePath)
    {
        std::cout << "\n=== ResourceLoader: Discovering Resources ===" << std::endl;

        // Clear stats
        ClearStats();

        // Get the resource manager to handle path resolution
        auto& resourceManager = ResourceManager::GetInstance();

        // Resolve the base path
        std::string resolvedBasePath = resourceManager.ResolvePath(basePath);

        if (resolvedBasePath.empty() || !fs::exists(resolvedBasePath)) {
            std::cerr << "ResourceLoader: Base path not found: " << basePath
                << " (resolved to: " << resolvedBasePath << ")" << std::endl;
            return;
        }

        std::cout << "Using base path: " << resolvedBasePath << std::endl;

        // Define resource paths
        std::string modelsPath = resolvedBasePath + "/models";
        std::string texturesPath = resolvedBasePath + "/textures";
        std::string shadersPath = resolvedBasePath + "/shaders";

        // Load each resource type
        LoadModels(modelsPath);
        LoadTextures(texturesPath);
        LoadShaders(shadersPath);

        std::cout << "=== Resource Discovery Complete ===" << std::endl;
        std::cout << "Discovered " << m_modelCount << " models" << std::endl;
        std::cout << "Discovered " << m_textureCount << " textures" << std::endl;
        std::cout << "Discovered " << m_shaderCount << " shaders" << std::endl;
    }

    std::vector<std::string> ResourceLoader::FindFiles(const fs::path& directory,
        const std::vector<std::string>& extensions)
    {
        std::vector<std::string> files;

        if (!fs::exists(directory) || !fs::is_directory(directory))
        {
            std::cerr << "Directory not found: " << directory << std::endl;
            return files;
        }

        for (const auto& entry : fs::recursive_directory_iterator(directory))
        {
            if (fs::is_regular_file(entry))
            {
                // Get the path and normalize it
                std::string filePath = entry.path().string();
                filePath = NormalizePath(filePath);

                std::string extension = fs::path(filePath).extension().string();

                // Convert to lowercase for case-insensitive comparison
                std::transform(extension.begin(), extension.end(), extension.begin(),
                    [](unsigned char c) { return std::tolower(c); });

                // Check if extension matches
                if (std::find(extensions.begin(), extensions.end(), extension) != extensions.end())
                {
                    files.push_back(filePath);
                }
            }
        }

        return files;
    }

    void ResourceLoader::LoadModels(const std::string& modelsPath)
    {
        std::cout << "\nDiscovering models in: " << modelsPath << std::endl;

        std::vector<std::string> modelExtensions = { ".obj", ".fbx", ".dae", ".3ds", ".blend" };
        auto modelFiles = FindFiles(modelsPath, modelExtensions);

        auto& resourceManager = ResourceManager::GetInstance();

        for (const auto& modelFile : modelFiles)
        {
            try
            {
                auto model = resourceManager.GetModel(modelFile);
                if (model)
                {
                    m_modelCount++;
                    std::cout << "  " << fs::path(modelFile).filename().string() << std::endl;
                }
            }
            catch (const std::exception& e)
            {
                std::cerr << "Failed to load model: " << modelFile
                    << " - " << e.what() << std::endl;
            }
        }
    }

    void ResourceLoader::LoadTextures(const std::string& texturesPath)
    {
        std::cout << "\nDiscovering textures in: " << texturesPath << std::endl;

        std::vector<std::string> textureExtensions = { ".png", ".jpg", ".jpeg", ".bmp", ".tga", ".dds" };
        auto textureFiles = FindFiles(texturesPath, textureExtensions);

        auto& resourceManager = ResourceManager::GetInstance();

        for (const auto& textureFile : textureFiles)
        {
            try
            {
                auto texture = resourceManager.GetTexture(textureFile);
                if (texture)
                {
                    m_textureCount++;
                    std::cout << "  " << fs::path(textureFile).filename().string() << std::endl;
                }
            }
            catch (const std::exception& e)
            {
                std::cerr << "Failed to load texture: " << textureFile
                    << " - " << e.what() << std::endl;
            }
        }
    }

    bool ResourceLoader::TryLoadShaderPair(const std::string& vsPath)
    {
        fs::path vsFilePath(vsPath);
        std::string vsStem = vsFilePath.stem().string();

        // Remove -VS suffix if present
        size_t vsSuffixPos = vsStem.find("-VS");
        if (vsSuffixPos != std::string::npos)
        {
            vsStem = vsStem.substr(0, vsSuffixPos);
        }

        // Try different fragment shader naming conventions
        std::vector<std::string> fsCandidates = {
            vsFilePath.parent_path().string() + "/" + vsStem + "-FS.fs",
            vsFilePath.parent_path().string() + "/" + vsStem + ".fs",
            vsFilePath.parent_path().string() + "/" + vsStem + ".frag"
        };

        for (const auto& fsCandidate : fsCandidates)
        {
            if (fs::exists(fsCandidate))
            {
                try
                {
                    auto& resourceManager = ResourceManager::GetInstance();
                    auto shader = std::make_shared<Shader>(vsPath, fsCandidate);
                    resourceManager.RegisterShader(vsStem, shader);
                    return true;
                }
                catch (const std::exception& e)
                {
                    std::cerr << "  Failed to compile shader: " << vsStem
                        << " - " << e.what() << std::endl;
                    return false;
                }
            }
        }

        return false;
    }

    void ResourceLoader::LoadShaders(const std::string& shadersPath)
    {
        std::cout << "\nDiscovering shaders in: " << shadersPath << std::endl;

        // Find all vertex shaders
        std::vector<std::string> vsExtensions = { ".vs", ".vert" };
        auto vsFiles = FindFiles(shadersPath, vsExtensions);

        for (const auto& vsFile : vsFiles)
        {
            if (TryLoadShaderPair(vsFile))
            {
                m_shaderCount++;
                std::cout << "  " << fs::path(vsFile).stem().string() << std::endl;
            }
        }

        // Also look for fragment shaders without matching vertex shaders
        std::vector<std::string> fsExtensions = { ".fs", ".frag" };
        auto fsFiles = FindFiles(shadersPath, fsExtensions);

        for (const auto& fsFile : fsFiles)
        {
            fs::path fsFilePath(fsFile);
            std::string fsStem = fsFilePath.stem().string();

            // Remove -FS suffix if present
            size_t fsSuffixPos = fsStem.find("-FS");
            if (fsSuffixPos != std::string::npos)
            {
                fsStem = fsStem.substr(0, fsSuffixPos);
            }

            // Check if we already loaded this shader
            auto& resourceManager = ResourceManager::GetInstance();
            if (!resourceManager.GetShader(fsStem))
            {
                // Try to find matching vertex shader
                std::string vsCandidate = fsFilePath.parent_path().string() + "/" + fsStem + "-VS.vs";
                if (!fs::exists(vsCandidate))
                {
                    vsCandidate = fsFilePath.parent_path().string() + "/" + fsStem + ".vs";
                }
                if (!fs::exists(vsCandidate))
                {
                    vsCandidate = fsFilePath.parent_path().string() + "/" + fsStem + ".vert";
                }

                if (fs::exists(vsCandidate) && TryLoadShaderPair(vsCandidate))
                {
                    m_shaderCount++;
                    std::cout << "  " << fsStem << " (from fragment shader)" << std::endl;
                }
            }
        }
    }

    // Helper function to normalize paths (convert \ to /)
    std::string ResourceLoader::NormalizePath(const std::string& path)
    {
        std::string normalized = path;

        // Replace all backslashes with forward slashes
        std::replace(normalized.begin(), normalized.end(), '\\', '/');

        // Ensure the path starts with ./ for consistency
        if (normalized.find("./") != 0 && normalized.find("../") != 0 &&
            !(normalized.length() > 1 && normalized[1] == ':')) // Not a Windows absolute path
        {
            normalized = "./" + normalized;
        }

        return normalized;
    }

    void ResourceLoader::ClearStats()
    {
        m_modelCount = 0;
        m_textureCount = 0;
        m_shaderCount = 0;
    }
}