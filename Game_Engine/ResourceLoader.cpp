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
        std::cout << "\n=== Loading All Resources ===" << std::endl;

        // Define resource paths
        std::string modelsPath = basePath + "/models";
        std::string texturesPath = basePath + "/images";
        std::string shadersPath = basePath + "/shaders";

        // Load each resource type
        LoadModels(modelsPath);
        LoadTextures(texturesPath);
        LoadShaders(shadersPath);

        std::cout << "=== Resource Loading Complete ===" << std::endl;
        std::cout << "Loaded " << m_loadedModels.size() << " models" << std::endl;
        std::cout << "Loaded " << m_loadedTextures.size() << " textures" << std::endl;
        std::cout << "Loaded " << m_loadedShaders.size() << " shaders" << std::endl;
        std::cout << "=================================" << std::endl;
    }

    void ResourceLoader::FindAllFiles(const fs::path& directory,
        const std::vector<std::string>& extensions,
        std::vector<std::string>& result)
    {
        if (!fs::exists(directory) || !fs::is_directory(directory))
        {
            std::cerr << "Directory not found: " << directory << std::endl;
            return;
        }

        for (const auto& entry : fs::recursive_directory_iterator(directory))
        {
            if (fs::is_regular_file(entry))
            {
                std::string extension = entry.path().extension().string();

                // Convert to lowercase for case-insensitive comparison
                std::transform(extension.begin(), extension.end(), extension.begin(),
                    [](unsigned char c) { return std::tolower(c); });

                // Check if extension matches
                if (std::find(extensions.begin(), extensions.end(), extension) != extensions.end())
                {
                    result.push_back(entry.path().string());
                }
            }
        }
    }

    void ResourceLoader::LoadModels(const std::string& modelsPath)
    {
        std::cout << "\nLoading models from: " << modelsPath << std::endl;

        std::vector<std::string> modelExtensions = { ".obj", ".fbx", ".dae", ".3ds", ".blend" };
        std::vector<std::string> modelFiles;

        FindAllFiles(modelsPath, modelExtensions, modelFiles);

        auto& resourceManager = ResourceManager::GetInstance();

        for (const auto& modelFile : modelFiles)
        {
            try
            {
                auto model = resourceManager.GetModel(modelFile);
                if (model)
                {
                    m_loadedModels.push_back(modelFile);
                    std::cout << fs::path(modelFile).filename().string() << std::endl;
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
        std::cout << "\nLoading textures from: " << texturesPath << std::endl;

        std::vector<std::string> textureExtensions = { ".png", ".jpg", ".jpeg", ".bmp", ".tga", ".dds" };
        std::vector<std::string> textureFiles;

        FindAllFiles(texturesPath, textureExtensions, textureFiles);

        auto& resourceManager = ResourceManager::GetInstance();

        for (const auto& textureFile : textureFiles)
        {
            try
            {
                auto texture = resourceManager.GetTexture(textureFile);
                if (texture)
                {
                    m_loadedTextures.push_back(textureFile);
                    std::cout << fs::path(textureFile).filename().string() << std::endl;
                }
            }
            catch (const std::exception& e)
            {
                std::cerr << "Failed to load texture: " << textureFile
                    << " - " << e.what() << std::endl;
            }
        }
    }

    void ResourceLoader::LoadShaders(const std::string& shadersPath)
    {
        std::cout << "\nLoading shaders from: " << shadersPath << std::endl;

        // Find all vertex shaders
        std::vector<std::string> vsFiles;
        FindAllFiles(shadersPath, { ".vs", ".vert" }, vsFiles);

        auto& resourceManager = ResourceManager::GetInstance();

        // Try to pair vertex and fragment shaders
        for (const auto& vsFile : vsFiles)
        {
            // Generate fragment shader filename
            fs::path vsPath(vsFile);
            std::string vsStem = vsPath.stem().string();

            // Remove -VS suffix if present
            size_t vsSuffixPos = vsStem.find("-VS");
            if (vsSuffixPos != std::string::npos)
            {
                vsStem = vsStem.substr(0, vsSuffixPos);
            }

            // Look for matching fragment shader
            fs::path fsPath = vsPath.parent_path() / (vsStem + "-FS.fs");
            if (!fs::exists(fsPath))
            {
                fsPath = vsPath.parent_path() / (vsStem + ".fs");
            }
            if (!fs::exists(fsPath))
            {
                fsPath = vsPath.parent_path() / (vsStem + ".frag");
            }

            if (fs::exists(fsPath))
            {
                try
                {
                    auto shader = std::make_shared<Shader>(vsFile, fsPath.string());
                    std::string shaderName = vsStem; // Use stem as shader name
                    resourceManager.RegisterShader(shaderName, shader);
                    std::cout << "RESOURCE LOADER : shader registered : " << shaderName << std::endl;

                    m_loadedShaders.push_back(shaderName);
                    std::cout << shaderName << " ("
                        << vsPath.filename().string() << " + "
                        << fsPath.filename().string() << ")" << std::endl;
                }
                catch (const std::exception& e)
                {
                    std::cerr << " Failed to load shader pair: " << vsFile
                        << " + " << fsPath << " - " << e.what() << std::endl;
                }
            }
        }
    }

    void ResourceLoader::ClearLists()
    {
        m_loadedModels.clear();
        m_loadedTextures.clear();
        m_loadedShaders.clear();
    }
}