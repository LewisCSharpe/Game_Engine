#pragma once

#include "Core.h"
#include "Scene.h"
#include "PostProcessingSystem.h"
#include "RenderSystem.h"
#include "WindowSystem.h"
#include <memory>
#include <string>
#include <unordered_map>
#include <type_traits>
#include <iostream>

namespace ENGINE
{
    /**
     * @brief SceneManager handles scene registration, loading, and transitions
     * Manages all available scenes and controls which scene is active
     */
    class SceneManager
    {
    public:
        SceneManager(std::shared_ptr<Core> core);
        ~SceneManager();

        // Scene management
        template<typename T, typename... Args>
        void RegisterScene(const std::string& sceneName, Args&&... args);
        
        void SetInitialScene(const std::string& sceneName);
        void LoadScene(const std::string& sceneName);
        std::string GetCurrentSceneName() const { return m_currentSceneName; }
        ScenePtr GetCurrentScene() const { return m_currentScene; }
        std::string GetActiveSceneName() const { return m_currentSceneName; }

        // Core access
        std::shared_ptr<Core> GetCore() const { return m_core; }

    private:
        std::shared_ptr<Core> m_core;

        // Scene registry
        std::unordered_map<std::string, ScenePtr> m_sceneRegistry;
        ScenePtr m_currentScene;
        std::string m_currentSceneName;
        std::string m_initialSceneName;
    };

    // Template implementation for RegisterScene
    template<typename T, typename... Args>
    void SceneManager::RegisterScene(const std::string& sceneName, Args&&... args)
    {
        static_assert(std::is_base_of<Scene, T>::value, "T must be derived from Scene");
        
        if (!m_core)
        {
            std::cerr << "SceneManager: Cannot register scene - Core is null." << std::endl;
            return;
        }

        // Create scene directly with Core weak pointer
        auto scene = std::make_shared<T>(CoreWeakPtr(m_core), std::forward<Args>(args)...);
        m_sceneRegistry[sceneName] = scene;
        std::cout << "SceneManager: Registered scene: " << sceneName << std::endl;
    }
}
