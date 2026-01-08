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
        SceneManager(const std::string& windowTitle = "Game Engine", int width = 800, int height = 600, const std::string& resourcePath = "assets");
        ~SceneManager();

        // Engine lifecycle
        void Initialize();
        void Run();
        void Cleanup();

        // Scene management
        template<typename T, typename... Args>
        void RegisterScene(const std::string& sceneName, Args&&... args);
        
        void SetInitialScene(const std::string& sceneName);
        void LoadScene(const std::string& sceneName);
        std::string GetCurrentSceneName() const { return m_currentSceneName; }
        ScenePtr GetCurrentScene() const { return m_currentScene; }

        // Core access
        std::shared_ptr<Core> GetCore() const { return m_core; }

    private:
        std::shared_ptr<Core> m_core;
        std::shared_ptr<WindowSystem> m_windowSystem;
        std::shared_ptr<RenderSystem> m_renderSystem;

        // Scene registry
        std::unordered_map<std::string, ScenePtr> m_sceneRegistry;
        ScenePtr m_currentScene;
        std::string m_currentSceneName;
        std::string m_initialSceneName;

        // Engine configuration
        std::string m_windowTitle;
        int m_windowWidth;
        int m_windowHeight;
        std::string m_resourcePath;
    };

    // Template implementation for RegisterScene
    template<typename T, typename... Args>
    void SceneManager::RegisterScene(const std::string& sceneName, Args&&... args)
    {
        static_assert(std::is_base_of<Scene, T>::value, "T must be derived from Scene");
        
        if (!m_core)
        {
            std::cerr << "SceneManager: Cannot register scene before Core is initialized. Call Initialize() first." << std::endl;
            return;
        }

        // Create scene directly with Core weak pointer
        auto scene = std::make_shared<T>(CoreWeakPtr(m_core), std::forward<Args>(args)...);
        m_sceneRegistry[sceneName] = scene;
        std::cout << "SceneManager: Registered scene: " << sceneName << std::endl;
    }
}
