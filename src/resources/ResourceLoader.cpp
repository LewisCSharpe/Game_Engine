#include "ResourceLoader.h"
#include "Shader.h"
#include <iostream>
#include <algorithm>
#include <fstream>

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

        ClearStats();

        auto& resourceManager = ResourceManager::GetInstance();

        // resolve the base path
        std::string resolvedBasePath = resourceManager.ResolvePath(basePath);

        if (resolvedBasePath.empty() || !fs::exists(resolvedBasePath)) 
        {
            std::cerr << "ResourceLoader: Base path not found: " << basePath << " (resolved to: " << resolvedBasePath << ")" << std::endl;
            return;
        }

        std::cout << "Using base path: " << resolvedBasePath << std::endl;

        fs::path baseFsPath(resolvedBasePath);
        std::string modelsPath = (baseFsPath / "models").string();
        std::string texturesPath = (baseFsPath / "textures").string();
        std::string shadersPath = (baseFsPath / "shaders").string();
        std::string fontsPath = (baseFsPath / "fonts").string();
        std::string scenesPath = (baseFsPath / "scenes").string();
        std::string audioPath = (baseFsPath / "audio").string();
        std::string postProcessingShadersPath = (baseFsPath / "shaders" / "postprocessing").string();

        // Load each resource type
        LoadModels(modelsPath);
        LoadTextures(texturesPath);
        LoadShaders(shadersPath);
        LoadPostProcessingShaders(postProcessingShadersPath);
        LoadFonts(fontsPath);
        LoadScenes(scenesPath);
        LoadAudio(audioPath);

        std::cout << "\n=== Resource Discovery Complete ===" << std::endl;
        std::cout << "  Models: " << m_modelCount << std::endl;
        std::cout << "  Textures: " << m_textureCount << std::endl;
        std::cout << "  Shaders: " << m_shaderCount << std::endl;
        std::cout << "  Fonts: " << m_fontCount << std::endl;
        std::cout << "  Audio: " << m_audioCount << std::endl;
        std::cout << "  Scenes: " << resourceManager.GetSceneCount() << std::endl;
    }

    std::vector<std::string> ResourceLoader::FindFiles(const fs::path& directory, const std::vector<std::string>& extensions)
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
                // Get the path
                std::string filePath = entry.path().string();

                std::string extension = fs::path(filePath).extension().string();

                // convert to lowercase for case insenisitive comparison
                std::transform(extension.begin(), extension.end(), extension.begin(), [](unsigned char c) { return std::tolower(c); });

                if (std::find(extensions.begin(), extensions.end(), extension) != extensions.end())
                {
                    files.push_back(filePath);
                }
            }
        }

        return files;
    }

    std::vector<std::string> ResourceLoader::FindFilesNonRecursive(const fs::path& directory, const std::vector<std::string>& extensions)
    {
        std::vector<std::string> files;

        if (!fs::exists(directory) || !fs::is_directory(directory))
        {
            std::cerr << "Directory not found: " << directory << std::endl;
            return files;
        }

        // only iterate direct children non-recursive
        for (const auto& entry : fs::directory_iterator(directory))
        {
            if (fs::is_regular_file(entry))
            {
                std::string filePath = entry.path().string();

                std::string extension = fs::path(filePath).extension().string();

                // convert to lowercase for case insenisitive comparison
                std::transform(extension.begin(), extension.end(), extension.begin(),[](unsigned char c) { return std::tolower(c); });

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

        std::vector<std::string> modelExtensions = { ".obj" }; // only obj for now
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
                std::cerr << "Failed to load model: " << modelFile << " - " << e.what() << std::endl;
            }
        }
    }

    void ResourceLoader::LoadTextures(const std::string& texturesPath)
    {
        std::cout << "\nDiscovering textures in: " << texturesPath << std::endl;

        std::vector<std::string> textureExtensions = { ".png", ".jpg" };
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
                std::cerr << "Failed to load texture: " << textureFile << " - " << e.what() << std::endl;
            }
        }
    }

    bool ResourceLoader::TryLoadShaderPair(const std::string& vsPath, bool isPostProcessing)
    {
        fs::path vsFilePath(vsPath);
        std::string vsStem = vsFilePath.stem().string();

        // Remove -VS suffix
        size_t vsSuffixPos = vsStem.find("-VS");
        if (vsSuffixPos == std::string::npos)
        {
            return false; // must have -VS suffix
        }
        vsStem = vsStem.substr(0, vsSuffixPos);

        // Look for matching fragment shader with -FS.fs naming convention
        fs::path parentPath = vsFilePath.parent_path();
        std::string fsPath = (parentPath / (vsStem + "-FS.fs")).string();

        if (!fs::exists(fsPath))
        {
            return false; // Matching fragment shader not found
        }

        try
        {
            auto& resourceManager = ResourceManager::GetInstance();
            auto shader = std::make_shared<Shader>(vsPath, fsPath);
            if (isPostProcessing)
            {
                resourceManager.RegisterPostProcessingShader(vsStem, shader);
            }
            else
            {
                resourceManager.RegisterShader(vsStem, shader);
            }
            return true;
        }
        catch (const std::exception& e)
        {
            std::cerr << "  Failed to compile shader: " << vsStem << " - " << e.what() << std::endl;
            return false;
        }
    }

    void ResourceLoader::LoadShaders(const std::string& shadersPath)
    {
        std::cout << "\nDiscovering regular shaders in: " << shadersPath << std::endl;

        // find all vertex shaders non-recursive to exclude postprocessing subdirectory
        std::vector<std::string> vsExtensions = { ".vs" };
        auto vsFiles = FindFilesNonRecursive(shadersPath, vsExtensions);

        // only include files ending with -VS.vs
        std::vector<std::string> filteredVsFiles;
        for (const auto& vsFile : vsFiles)
        {
            std::string filename = fs::path(vsFile).filename().string();
            if (filename.length() >= 6 && filename.substr(filename.length() - 6) == "-VS.vs")
            {
                filteredVsFiles.push_back(vsFile);
            }
        }

        for (const auto& vsFile : filteredVsFiles)
        {
            if (TryLoadShaderPair(vsFile, false))
            {
                m_shaderCount++;
                std::cout << "  " << fs::path(vsFile).stem().string() << std::endl;
            }
        }
    }

    void ResourceLoader::LoadPostProcessingShaders(const std::string& postProcessingShadersPath)
    {
        std::cout << "\nDiscovering post-processing shaders in: " << postProcessingShadersPath << std::endl;

        if (!fs::exists(postProcessingShadersPath) || !fs::is_directory(postProcessingShadersPath))
        {
            std::cout << "  Post-processing shaders directory not found: " << postProcessingShadersPath << std::endl;
            return;
        }

        // find all vertex shaders 
        std::vector<std::string> vsExtensions = { ".vs" };
        auto vsFiles = FindFiles(postProcessingShadersPath, vsExtensions);

        // only include files ending with -VS.vs
        std::vector<std::string> filteredVsFiles;
        for (const auto& vsFile : vsFiles)
        {
            std::string filename = fs::path(vsFile).filename().string();
            if (filename.length() >= 6 && filename.substr(filename.length() - 6) == "-VS.vs")
            {
                filteredVsFiles.push_back(vsFile);
            }
        }

        for (const auto& vsFile : filteredVsFiles)
        {
            if (TryLoadShaderPair(vsFile, true))
            {
                m_shaderCount++;
                std::cout << "  " << fs::path(vsFile).stem().string() << std::endl;
            }
        }
    }

    void ResourceLoader::LoadFonts(const std::string& fontsPath)
    {
        std::cout << "\nDiscovering fonts in: " << fontsPath << std::endl;

        std::vector<std::string> fontExtensions = { ".ttf" };
        auto fontFiles = FindFiles(fontsPath, fontExtensions);

        auto& resourceManager = ResourceManager::GetInstance();

        // Cache font file data, texture for font happens on demand
        for (const auto& fontFile : fontFiles)
        {
            try
            {
                // read font file 
                std::ifstream file(fontFile, std::ios::binary | std::ios::ate);
                if (!file.is_open())
                {
                    std::cerr << "Failed to open font file: " << fontFile << std::endl;
                    continue;
                }

                std::streamsize size = file.tellg();
                file.seekg(0, std::ios::beg);

                std::vector<unsigned char> fontData(size);
                if (!file.read(reinterpret_cast<char*>(fontData.data()), size))
                {
                    std::cerr << "Failed to read font file: " << fontFile << std::endl;
                    continue;
                }

                // Cache the font data (no texture generation yet)
                resourceManager.CacheFontData(fontFile, fontData);
                m_fontCount++;
                std::cout << "  " << fs::path(fontFile).filename().string() << " (cached, textures generated on-demand)" << std::endl;
            }
            catch (const std::exception& e)
            {
                std::cerr << "Failed to cache font data: " << fontFile << " - " << e.what() << std::endl;
            }
        }
    }

    void ResourceLoader::LoadScenes(const std::string& scenesPath)
    {
        std::cout << "\nDiscovering scene files in: " << scenesPath << std::endl;

        std::vector<std::string> sceneExtensions = { ".scene" };
        auto sceneFiles = FindFilesNonRecursive(scenesPath, sceneExtensions);

        auto& resourceManager = ResourceManager::GetInstance();

        for (const auto& sceneFile : sceneFiles)
        {
            fs::path sceneFilePath(sceneFile);
            std::string filename = sceneFilePath.filename().string();
            
            std::string scenePath = "scenes/" + filename;
            
            resourceManager.m_scenePaths.push_back(scenePath);
            std::cout << "  " << filename << " -> " << scenePath << std::endl;
        }
    }

    void ResourceLoader::LoadAudio(const std::string& audioPath)
    {
        std::cout << "\nDiscovering audio files in: " << audioPath << std::endl;

        std::vector<std::string> audioExtensions = { ".mp3" };
        auto audioFiles = FindFiles(audioPath, audioExtensions);

        auto& resourceManager = ResourceManager::GetInstance();

        for (const auto& audioFile : audioFiles)
        {
            try
            {
                auto audio = resourceManager.GetAudio(audioFile);
                if (audio)
                {
                    m_audioCount++;
                    std::cout << "  " << fs::path(audioFile).filename().string() << std::endl;
                }
            }
            catch (const std::exception& e)
            {
                std::cerr << "Failed to load audio: " << audioFile << " - " << e.what() << std::endl;
            }
        }
    }

    void ResourceLoader::ClearStats()
    {
        m_modelCount = 0;
        m_textureCount = 0;
        m_shaderCount = 0;
        m_fontCount = 0;
        m_audioCount = 0;
    }
}