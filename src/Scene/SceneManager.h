#pragma once

#include "Core.h"
#include "Scene.h"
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
        /**
         * @brief Construct scene manager
         */
        SceneManager(std::shared_ptr<Core> core);
        ~SceneManager();

        /**
         * @brief Register scene type
         */
        template<typename T, typename... Args>
        void RegisterScene(const std::string& sceneName, Args&&... args);
        
        /**
         * @brief Set initial scene to load
         */
        void SetInitialScene(const std::string& sceneName);
        /**
         * @brief Load scene by name
         */
        void LoadScene(const std::string& sceneName);
        /**
         * @brief Get current scene name
         */
        std::string GetCurrentSceneName() const { return m_currentSceneName; }
        /**
         * @brief Get current scene
         */
        ScenePtr GetCurrentScene() const { return m_currentScene; }

        /**
         * @brief Get core instance
         */
        std::shared_ptr<Core> GetCore() const { return m_core; }

    private:
        std::shared_ptr<Core> m_core;

        std::unordered_map<std::string, ScenePtr> m_sceneRegistry;
        ScenePtr m_currentScene;
        std::string m_currentSceneName;
        std::string m_initialSceneName;
    };

    template<typename T, typename... Args>
    void SceneManager::RegisterScene(const std::string& sceneName, Args&&... args)
    {
        static_assert(std::is_base_of<Scene, T>::value, "T must be derived from Scene");
        
        if (!m_core)
        {
            std::cerr << "SceneManager: Cannot register scene - Core is null." << std::endl;
            return;
        }

        auto scene = std::make_shared<T>(CoreWeakPtr(m_core), std::forward<Args>(args)...);
        m_sceneRegistry[sceneName] = scene;
        std::cout << "SceneManager: Registered scene: " << sceneName << std::endl;
    }
}
