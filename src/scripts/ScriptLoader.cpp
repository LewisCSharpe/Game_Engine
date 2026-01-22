#include "ScriptLoader.h"
#include "EngineAPI.h"
#include <iostream>
#include <filesystem>
#include <algorithm>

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
        if (!fs::exists(scriptsPath) || !fs::is_directory(scriptsPath))
        {
            return 0;
        }

        int loadedCount = 0;
        
#ifdef _WIN32
        const std::string scriptExtension = ".dll";
#else
        const std::string scriptExtension = ".so";  // .dylib for macOS if needed
#endif

        for (const auto& entry : fs::recursive_directory_iterator(scriptsPath))
        {
            if (!entry.is_regular_file())
            {
                continue;
            }

            if (entry.path().extension().string() == scriptExtension && LoadScriptDLL(entry.path().string()))
            {
                loadedCount++;
            }
        }

        return loadedCount;
    }

    bool ScriptLoader::LoadScriptDLL(const std::string& dllPath)
    {
        if (IsDLLLoaded(dllPath))
        {
            return true;
        }

#ifdef _WIN32
        DLLHandle handle = LoadLibraryA(dllPath.c_str());
        if (!handle)
        {
            std::cerr << "Failed to load DLL: " << dllPath << " (Error: " << GetLastError() << ")" << std::endl;
            return false;
        }
#else
        DLLHandle handle = dlopen(dllPath.c_str(), RTLD_LAZY);
        if (!handle)
        {
            const char* error = dlerror();
            std::cerr << "Failed to load shared library: " << dllPath << " (Error: " << (error ? error : "unknown") << ")" << std::endl;
            return false;
        }
#endif

        auto& scriptRegistry = ScriptRegistry::GetInstance();
        auto scriptsBefore = scriptRegistry.GetAllScriptNames();
        
        // Register Engine API functions in the scripts DLL
        RegisterEngineAPIInDLL(handle);
        
        // Register scripts from this DLL
        if (!RegisterScriptsFromDLL(handle, dllPath))
        {
            std::cerr << "Failed to register scripts from DLL: " << dllPath << std::endl;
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

        // Output loaded scripts
        if (!newScripts.empty())
        {
            std::string dllName = fs::path(dllPath).filename().string();
            std::cout << "ScriptLoader: Loaded " << newScripts.size() << " script(s) from " << dllName << ":" << std::endl;
            for (const auto& scriptName : newScripts)
            {
                std::cout << "  - " << scriptName << std::endl;
            }
        }

        return true;
    }

    void ScriptLoader::UnloadScriptDLL(const std::string& dllPath)
    {
        auto it = m_loadedDLLs.find(dllPath);
        if (it == m_loadedDLLs.end())
        {
            return;
        }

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
        while (!m_loadedDLLs.empty())
        {
            UnloadScriptDLL(m_loadedDLLs.begin()->first);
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
        paths.reserve(m_loadedDLLs.size());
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
        typedef void (*RegisterScriptsFunc)(ScriptRegistry*);
        
#ifdef _WIN32
        RegisterScriptsFunc registerFunc = (RegisterScriptsFunc)GetProcAddress(handle, "RegisterScripts");
#else
        RegisterScriptsFunc registerFunc = (RegisterScriptsFunc)dlsym(handle, "RegisterScripts");
#endif
        
        if (!registerFunc)
        {
            std::cerr << "DLL does not export 'RegisterScripts' function: " << dllPath << std::endl;
            return false;
        }

        registerFunc(&ScriptRegistry::GetInstance());
        return true;
    }

    void ScriptLoader::RegisterEngineAPIInDLL(DLLHandle handle)
    {
        auto& engineFuncs = ENGINE::Engine::GetEngineAPIFunctions();
        
        typedef void (*RegisterEngineAPIFunc)(const ENGINE::Engine::EngineAPIFunctions*);
        
#ifdef _WIN32
        RegisterEngineAPIFunc registerFunc = (RegisterEngineAPIFunc)GetProcAddress(handle, "RegisterEngineAPI");
#else
        RegisterEngineAPIFunc registerFunc = (RegisterEngineAPIFunc)dlsym(handle, "RegisterEngineAPI");
#endif
        
        if (registerFunc)
        {
            registerFunc(&engineFuncs);
        }
        else
        {
            std::cerr << "WARNING: Scripts DLL does not export 'RegisterEngineAPI' function. Engine API functions will not be available to scripts!" << std::endl;
        }
    }
}
