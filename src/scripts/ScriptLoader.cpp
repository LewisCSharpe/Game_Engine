#include "ScriptLoader.h"
#include <iostream>
#include <filesystem>

namespace fs = std::filesystem;

namespace ENGINE
{
    ScriptLoader& ScriptLoader::GetInstance()
    {
        static ScriptLoader instance;
        return instance;
    }

    ScriptLoader::~ScriptLoader()
    {
        UnloadAllScriptDLLs();
    }

    int ScriptLoader::LoadScriptsFromDirectory(const std::string& scriptsPath)
    {
        std::cout << "\n=== Loading Script DLLs from: " << scriptsPath << " ===" << std::endl;

        if (!fs::exists(scriptsPath) || !fs::is_directory(scriptsPath))
        {
            std::cout << "  Scripts directory not found: " << scriptsPath << std::endl;
            return 0;
        }

        int loadedCount = 0;
        
#ifdef _WIN32
        // Look for .dll files on Windows
        std::vector<std::string> extensions = { ".dll" };
#else
        // Look for .so files on Linux, .dylib on macOS
        std::vector<std::string> extensions = { ".so", ".dylib" };
#endif

        for (const auto& entry : fs::recursive_directory_iterator(scriptsPath))
        {
            if (entry.is_regular_file())
            {
                std::string extension = entry.path().extension().string();
                
                // Check if it's a script DLL
                bool isScriptDLL = false;
                for (const auto& ext : extensions)
                {
                    if (extension == ext)
                    {
                        isScriptDLL = true;
                        break;
                    }
                }

                if (isScriptDLL)
                {
                    std::string dllPath = entry.path().string();
                    if (LoadScriptDLL(dllPath))
                    {
                        loadedCount++;
                    }
                }
            }
        }

        std::cout << "  Loaded " << loadedCount << " script DLL(s)" << std::endl;
        return loadedCount;
    }

    bool ScriptLoader::LoadScriptDLL(const std::string& dllPath)
    {
        // Check if already loaded
        if (IsDLLLoaded(dllPath))
        {
            std::cout << "  DLL already loaded: " << dllPath << std::endl;
            return true;
        }

        std::cout << "  Loading script DLL: " << dllPath << std::endl;

#ifdef _WIN32
        DLLHandle handle = LoadLibraryA(dllPath.c_str());
        if (!handle)
        {
            DWORD error = GetLastError();
            std::cerr << "    Failed to load DLL: " << dllPath << " (Error: " << error << ")" << std::endl;
            return false;
        }
#else
        DLLHandle handle = dlopen(dllPath.c_str(), RTLD_LAZY);
        if (!handle)
        {
            const char* error = dlerror();
            std::cerr << "    Failed to load shared library: " << dllPath << " (Error: " << (error ? error : "unknown") << ")" << std::endl;
            return false;
        }
#endif

        // Get current script count to track which scripts came from this DLL
        auto& scriptRegistry = ScriptRegistry::GetInstance();
        auto scriptsBefore = scriptRegistry.GetAllScriptNames();
        
        // Register scripts from this DLL
        if (!RegisterScriptsFromDLL(handle, dllPath))
        {
            std::cerr << "    Failed to register scripts from DLL: " << dllPath << std::endl;
#ifdef _WIN32
            FreeLibrary(handle);
#else
            dlclose(handle);
#endif
            return false;
        }

        // Track which scripts were registered from this DLL
        auto scriptsAfter = scriptRegistry.GetAllScriptNames();
        std::vector<std::string> newScripts;
        for (const auto& name : scriptsAfter)
        {
            if (std::find(scriptsBefore.begin(), scriptsBefore.end(), name) == scriptsBefore.end())
            {
                newScripts.push_back(name);
            }
        }

        // Store the loaded DLL with script names
        LoadedDLL loadedDLL;
        loadedDLL.handle = handle;
        loadedDLL.path = dllPath;
        loadedDLL.scriptNames = newScripts;
        m_loadedDLLs[dllPath] = loadedDLL;

        std::cout << "    Successfully loaded and registered scripts from: " << dllPath << std::endl;
        return true;
    }

    void ScriptLoader::UnloadScriptDLL(const std::string& dllPath)
    {
        auto it = m_loadedDLLs.find(dllPath);
        if (it == m_loadedDLLs.end())
        {
            return;
        }

        std::cout << "  Unloading script DLL: " << dllPath << std::endl;

        // IMPORTANT: Unregister scripts BEFORE unloading the DLL
        // This prevents access violations when ScriptRegistry tries to destroy
        // function objects that reference code in the DLL
        auto& scriptRegistry = ScriptRegistry::GetInstance();
        for (const auto& scriptName : it->second.scriptNames)
        {
            scriptRegistry.UnregisterScript(scriptName);
        }

#ifdef _WIN32
        FreeLibrary(it->second.handle);
#else
        dlclose(it->second.handle);
#endif

        m_loadedDLLs.erase(it);
    }

    void ScriptLoader::UnloadAllScriptDLLs()
    {
        std::vector<std::string> paths;
        for (const auto& pair : m_loadedDLLs)
        {
            paths.push_back(pair.first);
        }

        for (const auto& path : paths)
        {
            UnloadScriptDLL(path);
        }
    }

    bool ScriptLoader::ReloadScriptDLL(const std::string& dllPath)
    {
        UnloadScriptDLL(dllPath);
        return LoadScriptDLL(dllPath);
    }

    std::vector<std::string> ScriptLoader::GetLoadedDLLPaths() const
    {
        std::vector<std::string> paths;
        for (const auto& pair : m_loadedDLLs)
        {
            paths.push_back(pair.first);
        }
        return paths;
    }

    bool ScriptLoader::IsDLLLoaded(const std::string& dllPath) const
    {
        return m_loadedDLLs.find(dllPath) != m_loadedDLLs.end();
    }

    bool ScriptLoader::RegisterScriptsFromDLL(DLLHandle handle, const std::string& dllPath)
    {
        // DLLs must export a function with this signature:
        // extern "C" void RegisterScripts(ENGINE::ScriptRegistry* registry)
        
#ifdef _WIN32
        // Get the function pointer
        typedef void (*RegisterScriptsFunc)(ScriptRegistry*);
        RegisterScriptsFunc registerFunc = (RegisterScriptsFunc)GetProcAddress(
            handle, "RegisterScripts");
        
        if (!registerFunc)
        {
            std::cerr << "    DLL does not export 'RegisterScripts' function: " << dllPath << std::endl;
            return false;
        }

        // Call the registration function
        registerFunc(&ScriptRegistry::GetInstance());
#else
        // Get the function pointer
        typedef void (*RegisterScriptsFunc)(ScriptRegistry*);
        RegisterScriptsFunc registerFunc = (RegisterScriptsFunc)dlsym(handle, "RegisterScripts");
        
        if (!registerFunc)
        {
            const char* error = dlerror();
            std::cerr << "    DLL does not export 'RegisterScripts' function: " << dllPath;
            if (error)
            {
                std::cerr << " (Error: " << error << ")";
            }
            std::cerr << std::endl;
            return false;
        }

        // Call the registration function
        registerFunc(&ScriptRegistry::GetInstance());
#endif

        return true;
    }
}
