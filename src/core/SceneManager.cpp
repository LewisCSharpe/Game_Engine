#include "SceneManager.h"
#include "SimpleTestScene.h"
#include <iostream>

namespace ENGINE
{
    SceneManager::SceneManager(std::shared_ptr<Core> core)
        : m_core(core)
    {
    }

    SceneManager::~SceneManager()
    {
        m_sceneRegistry.clear();
        m_currentScene.reset();
    }

    void SceneManager::LoadScene(const std::string& sceneName)
    {
        auto it = m_sceneRegistry.find(sceneName);
        if (it != m_sceneRegistry.end())
        {
            m_currentScene = it->second;
            m_currentSceneName = sceneName;
            if (m_core)
            {
                m_core->SetActiveScene(m_currentScene);
            }
            std::cout << "SceneManager: Loaded scene: " << sceneName << std::endl;
        }
        else
        {
            std::cerr << "SceneManager: Scene not found: " << sceneName << std::endl;
            std::cerr << "Available scenes: ";
            for (const auto& pair : m_sceneRegistry)
            {
                std::cerr << pair.first << " ";
            }
            std::cerr << std::endl;
        }
    }

    void SceneManager::SetInitialScene(const std::string& sceneName)
    {
        m_initialSceneName = sceneName;
        // If scene is already registered, load it immediately
        if (m_core && m_sceneRegistry.find(sceneName) != m_sceneRegistry.end())
        {
            LoadScene(sceneName);
        }
    }
}
