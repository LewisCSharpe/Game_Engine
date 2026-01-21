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
     * @brief Loads and manages dynamically loaded script DLLs/shared libraries
     * Allows user scripts to be compiled separately and loaded at runtime
     * Similar to Unity's script compilation system
     */
    class ScriptLoader
    {
    public:
        static ScriptLoader& GetInstance();

        // Delete copy constructor and assignment operator
        ScriptLoader(const ScriptLoader&) = delete;
        ScriptLoader& operator=(const ScriptLoader&) = delete;

        /**
         * @brief Load all script DLLs from a directory
         * @param scriptsPath Path to directory containing script DLLs
         * @return Number of scripts successfully loaded
         */
        int LoadScriptsFromDirectory(const std::string& scriptsPath);

        /**
         * @brief Load a single script DLL
         * @param dllPath Full path to the DLL file
         * @return true if loaded successfully, false otherwise
         */
        bool LoadScriptDLL(const std::string& dllPath);

        /**
         * @brief Unload a script DLL
         * @param dllPath Full path to the DLL file
         */
        void UnloadScriptDLL(const std::string& dllPath);

        /**
         * @brief Unload all script DLLs
         */
        void UnloadAllScriptDLLs();

        /**
         * @brief Reload a script DLL (useful for hot-reloading during development)
         * @param dllPath Full path to the DLL file
         * @return true if reloaded successfully, false otherwise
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
#else
        using DLLHandle = void*;
#endif

        struct LoadedDLL
        {
            DLLHandle handle;
            std::string path;
            std::vector<std::string> scriptNames; // Scripts registered from this DLL
        };

        /**
         * @brief Extract script factory functions from a loaded DLL
         * DLLs must export a function: void RegisterScripts(ScriptRegistry*)
         */
        bool RegisterScriptsFromDLL(DLLHandle handle, const std::string& dllPath);

        /**
         * @brief Register Engine API functions in a loaded DLL
         * DLLs must export a function: void RegisterEngineAPI(const EngineAPIFunctions*)
         */
        void RegisterEngineAPIInDLL(DLLHandle handle);

        std::unordered_map<std::string, LoadedDLL> m_loadedDLLs;
    };
}
