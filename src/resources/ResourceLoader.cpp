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

        // Define resource paths using filesystem path operations
        fs::path baseFsPath(resolvedBasePath);
        std::string modelsPath = (baseFsPath / "models").string();
        std::string texturesPath = (baseFsPath / "textures").string();
        std::string shadersPath = (baseFsPath / "shaders").string();
        std::string fontsPath = (baseFsPath / "fonts").string();
        std::string scenesPath = (baseFsPath / "scenes").string();
        std::string scriptsPath = (baseFsPath / "scripts").string();
        std::string audioPath = (baseFsPath / "audio").string();

        // Load each resource type
        LoadModels(modelsPath);
        LoadTextures(texturesPath);
        LoadShaders(shadersPath);
        std::string postProcessingShadersPath = (baseFsPath / "shaders" / "postprocessing").string();
        LoadPostProcessingShaders(postProcessingShadersPath);
        LoadFonts(fontsPath);
        LoadScenes(scenesPath);
        LoadScripts(scriptsPath);
        LoadAudio(audioPath);

        std::cout << "\n=== Resource Discovery Complete ===" << std::endl;
        std::cout << "  Models: " << m_modelCount << std::endl;
        std::cout << "  Textures: " << m_textureCount << std::endl;
        std::cout << "  Shaders: " << m_shaderCount << std::endl;
        std::cout << "  Fonts: " << m_fontCount << std::endl;
        std::cout << "  Audio: " << m_audioCount << std::endl;
        std::cout << "  Scenes: " << resourceManager.GetSceneCount() << std::endl;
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
                // Get the path
                std::string filePath = entry.path().string();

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

    std::vector<std::string> ResourceLoader::FindFilesNonRecursive(const fs::path& directory,
        const std::vector<std::string>& extensions)
    {
        std::vector<std::string> files;

        if (!fs::exists(directory) || !fs::is_directory(directory))
        {
            std::cerr << "Directory not found: " << directory << std::endl;
            return files;
        }

        // Non-recursive: only iterate direct children
        for (const auto& entry : fs::directory_iterator(directory))
        {
            if (fs::is_regular_file(entry))
            {
                // Get the path
                std::string filePath = entry.path().string();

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

    bool ResourceLoader::TryLoadShaderPair(const std::string& vsPath, bool isPostProcessing)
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
        fs::path parentPath = vsFilePath.parent_path();
        std::vector<std::string> fsCandidates = {
            (parentPath / (vsStem + "-FS.fs")).string(),
            (parentPath / (vsStem + ".fs")).string(),
            (parentPath / (vsStem + ".frag")).string()
        };

        for (const auto& fsCandidate : fsCandidates)
        {
            if (fs::exists(fsCandidate))
            {
                try
                {
                    auto& resourceManager = ResourceManager::GetInstance();
                    auto shader = std::make_shared<Shader>(vsPath, fsCandidate);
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
        std::cout << "\nDiscovering regular shaders in: " << shadersPath << std::endl;

        // Find all vertex shaders (non-recursive to exclude postprocessing subdirectory)
        std::vector<std::string> vsExtensions = { ".vs", ".vert" };
        auto vsFiles = FindFilesNonRecursive(shadersPath, vsExtensions);

        for (const auto& vsFile : vsFiles)
        {
            if (TryLoadShaderPair(vsFile, false))
            {
                m_shaderCount++;
                std::cout << "  " << fs::path(vsFile).stem().string() << std::endl;
            }
        }

        // Also look for fragment shaders without matching vertex shaders
        std::vector<std::string> fsExtensions = { ".fs", ".frag" };
        auto fsFiles = FindFilesNonRecursive(shadersPath, fsExtensions);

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
            if (!resourceManager.GetShader(fsStem) && !resourceManager.IsPostProcessingShader(fsStem))
            {
                // Try to find matching vertex shader
                fs::path parentPath = fsFilePath.parent_path();
                std::string vsCandidate = (parentPath / (fsStem + "-VS.vs")).string();
                if (!fs::exists(vsCandidate))
                {
                    vsCandidate = (parentPath / (fsStem + ".vs")).string();
                }
                if (!fs::exists(vsCandidate))
                {
                    vsCandidate = (parentPath / (fsStem + ".vert")).string();
                }

                if (fs::exists(vsCandidate) && TryLoadShaderPair(vsCandidate, false))
                {
                    m_shaderCount++;
                    std::cout << "  " << fsStem << " (from fragment shader)" << std::endl;
                }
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

        // Find all vertex shaders (recursive in case there are subdirectories)
        std::vector<std::string> vsExtensions = { ".vs", ".vert" };
        auto vsFiles = FindFiles(postProcessingShadersPath, vsExtensions);

        for (const auto& vsFile : vsFiles)
        {
            if (TryLoadShaderPair(vsFile, true))
            {
                m_shaderCount++;
                std::cout << "  " << fs::path(vsFile).stem().string() << std::endl;
            }
        }

        // Also look for fragment shaders without matching vertex shaders
        std::vector<std::string> fsExtensions = { ".fs", ".frag" };
        auto fsFiles = FindFiles(postProcessingShadersPath, fsExtensions);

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
            if (!resourceManager.IsPostProcessingShader(fsStem))
            {
                // Try to find matching vertex shader
                fs::path parentPath = fsFilePath.parent_path();
                std::string vsCandidate = (parentPath / (fsStem + "-VS.vs")).string();
                if (!fs::exists(vsCandidate))
                {
                    vsCandidate = (parentPath / (fsStem + ".vs")).string();
                }
                if (!fs::exists(vsCandidate))
                {
                    vsCandidate = (parentPath / (fsStem + ".vert")).string();
                }

                if (fs::exists(vsCandidate) && TryLoadShaderPair(vsCandidate, true))
                {
                    m_shaderCount++;
                    std::cout << "  " << fsStem << " (from fragment shader)" << std::endl;
                }
            }
        }
    }

    void ResourceLoader::LoadFonts(const std::string& fontsPath)
    {
        std::cout << "\nDiscovering fonts in: " << fontsPath << std::endl;

        std::vector<std::string> fontExtensions = { ".ttf", ".otf" };
        auto fontFiles = FindFiles(fontsPath, fontExtensions);

        auto& resourceManager = ResourceManager::GetInstance();

        // Cache font file data (no texture generation - that happens on-demand)
        for (const auto& fontFile : fontFiles)
        {
            try
            {
                // Read font file into memory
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
                std::cerr << "Failed to cache font data: " << fontFile
                    << " - " << e.what() << std::endl;
            }
        }
    }

    void ResourceLoader::LoadScenes(const std::string& scenesPath)
    {
        std::cout << "\nDiscovering scene files in: " << scenesPath << std::endl;

        // Only search directly in assets/scenes folder (non-recursive)
        std::vector<std::string> sceneExtensions = { ".scene" };
        auto sceneFiles = FindFilesNonRecursive(scenesPath, sceneExtensions);

        auto& resourceManager = ResourceManager::GetInstance();

        for (const auto& sceneFile : sceneFiles)
        {
            // Extract just the filename and store as "scenes/SceneName.scene"
            fs::path sceneFilePath(sceneFile);
            std::string filename = sceneFilePath.filename().string();
            
            // Store in simple format: "scenes/SceneName.scene"
            std::string scenePath = "scenes/" + filename;
            
            resourceManager.m_scenePaths.push_back(scenePath);
            std::cout << "  " << filename << " -> " << scenePath << std::endl;
        }
        
        // Sort scene paths
        std::sort(resourceManager.m_scenePaths.begin(), resourceManager.m_scenePaths.end());
    }

    void ResourceLoader::LoadScripts(const std::string& scriptsPath)
    {
        // User scripts are now compiled as DLLs and loaded dynamically
        // Actual loading happens in Core::Initialize() via ScriptLoader::LoadScriptsFromDirectory()
        // This method is kept for compatibility but does nothing (no output needed)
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
                std::cerr << "Failed to load audio: " << audioFile
                    << " - " << e.what() << std::endl;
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