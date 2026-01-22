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

        // Load each resource type
        LoadModels(modelsPath);
        LoadTextures(texturesPath);
        LoadShaders(shadersPath);
        std::string postProcessingShadersPath = (baseFsPath / "shaders" / "postprocessing").string();
        LoadPostProcessingShaders(postProcessingShadersPath);
        LoadFonts(fontsPath);
        LoadScenes(scenesPath);
        LoadScripts(scriptsPath);

        std::cout << "=== Resource Discovery Complete ===" << std::endl;
        std::cout << "Discovered " << m_modelCount << " models" << std::endl;
        std::cout << "Discovered " << m_textureCount << " textures" << std::endl;
        std::cout << "Discovered " << m_shaderCount << " shaders" << std::endl;
        std::cout << "Discovered " << m_fontCount << " fonts" << std::endl;
        std::cout << "Discovered " << resourceManager.GetSceneCount() << " scene files" << std::endl;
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

        std::vector<std::string> sceneExtensions = { ".scene" };
        auto sceneFiles = FindFiles(scenesPath, sceneExtensions);

        auto& resourceManager = ResourceManager::GetInstance();

        for (const auto& sceneFile : sceneFiles)
        {
            // Store relative path from assets root
            fs::path sceneFilePath(sceneFile);
            fs::path assetRoot = resourceManager.GetAssetPath("");
            
            std::string relativePath;
            try
            {
                relativePath = fs::relative(sceneFilePath, assetRoot).string();
                // Normalize path separators
                std::replace(relativePath.begin(), relativePath.end(), '\\', '/');
            }
            catch (...)
            {
                // If relative path fails, use the full path
                relativePath = sceneFile;
            }
            
            resourceManager.m_scenePaths.push_back(relativePath);
            std::cout << "  " << sceneFilePath.filename().string() << " -> " << relativePath << std::endl;
        }
        
        // Sort scene paths
        std::sort(resourceManager.m_scenePaths.begin(), resourceManager.m_scenePaths.end());
    }

    void ResourceLoader::LoadScripts(const std::string& scriptsPath)
    {
        std::cout << "\nDiscovering scripts in: " << scriptsPath << std::endl;

        // User scripts are now compiled as DLLs and loaded dynamically
        // This method is kept for compatibility but actual loading happens in Core::Initialize()
        // via ScriptLoader::LoadScriptsFromDirectory()
        
        if (!fs::exists(scriptsPath) || !fs::is_directory(scriptsPath))
        {
            std::cout << "  Scripts directory not found: " << scriptsPath << std::endl;
            return;
        }

        // Find script DLL files
#ifdef _WIN32
        std::vector<std::string> scriptExtensions = { ".dll" };
#else
        std::vector<std::string> scriptExtensions = { ".so", ".dylib" };
#endif
        auto scriptFiles = FindFiles(scriptsPath, scriptExtensions);
        
        std::cout << "  Found " << scriptFiles.size() << " script DLL file(s)" << std::endl;
        for (const auto& scriptFile : scriptFiles)
        {
            std::string filename = fs::path(scriptFile).filename().string();
            std::cout << "    " << filename << std::endl;
        }
        
        // Note: Actual DLL loading happens in Core::Initialize() via ScriptLoader
        // This discovery is just for informational purposes
    }

    void ResourceLoader::ClearStats()
    {
        m_modelCount = 0;
        m_textureCount = 0;
        m_shaderCount = 0;
        m_fontCount = 0;
    }
}