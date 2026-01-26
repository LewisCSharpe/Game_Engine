#pragma once

#include "Script.h"
#include "ScriptRegistry.h"
#include <string>
#include <memory>
#include <vector>
#include <unordered_map>

#ifdef _WIN32
#include <windows.h>
#else
#include <dlfcn.h>
#endif

namespace ENGINE
{
    /**
     * @brief Loads and manages dynamically loaded script DLLs / shared libraries
     * Allows user scripts to be compiled separately and loaded at runtime
     */
    class ScriptLoader
    {
    public:
        static ScriptLoader& GetInstance();

        ScriptLoader(const ScriptLoader&) = delete;
        ScriptLoader& operator=(const ScriptLoader&) = delete;

        /**
         * @brief Load all script DLLs from a directory
         */
        int LoadScriptsFromDirectory(const std::string& scriptsPath);

        /**
         * @brief Load a single script DLL
         */
        bool LoadScriptDLL(const std::string& dllPath);

        /**
         * @brief Unload a script DLL
         */
        void UnloadScriptDLL(const std::string& dllPath);

        /**
         * @brief Unload all script DLLs
         */
        void UnloadAllScriptDLLs();

        /**
         * @brief Reload a script DLL (useful for hot-reloading during development)
         */
        bool ReloadScriptDLL(const std::string& dllPath);

        /**
         * @brief Get list of loaded script DLL paths
         */
        std::vector<std::string> GetLoadedDLLPaths() const;

        /**
         * @brief Check if a DLL is currently loaded
         */
        bool IsDLLLoaded(const std::string& dllPath) const;

    private:
        ScriptLoader() = default;
        ~ScriptLoader();

        // Internal DLL handle type
#ifdef _WIN32
        using DLLHandle = HMODULE;
#endif

        struct LoadedDLL
        {
            DLLHandle handle;
            std::string path;
            std::vector<std::string> scriptNames; // Scripts registered from this DLL
        };

        /**
         * @brief Extract script factory functions from a loaded DLL
         */
        bool RegisterScriptsFromDLL(DLLHandle handle, const std::string& dllPath);

        /**
         * @brief Register Engine API functions in a loaded DLL
         */
        void RegisterEngineAPIInDLL(DLLHandle handle);

        std::unordered_map<std::string, LoadedDLL> m_loadedDLLs;
    };
}
