#include "SceneManager.h"
#include "SimpleTestScene.h"
#include <iostream>

namespace ENGINE
{
    SceneManager::SceneManager(const std::string& windowTitle, int width, int height, const std::string& resourcePath)
        : m_windowTitle(windowTitle)
        , m_windowWidth(width)
        , m_windowHeight(height)
        , m_resourcePath(resourcePath)
    {
    }

    SceneManager::~SceneManager()
    {
        Cleanup();
    }

    void SceneManager::Initialize()
    {
        std::cout << "=======================================" << std::endl;
        std::cout << "    Scene Manager - Initializing" << std::endl;
        std::cout << "=======================================" << std::endl;

        // Create core engine with window (resources will be loaded by Core::Initialize())
        m_core = Core::Create(m_windowTitle, m_windowWidth, m_windowHeight, m_resourcePath);

        // Get engine systems
        m_windowSystem = m_core->GetWindowSystem();
        m_renderSystem = m_core->GetRenderSystem();

        // Register all available scenes
        // Note: Scenes will be set up after resources are loaded in Core::Start()
        RegisterScene<SimpleTestScene>("SimpleTestScene");

        // Set initial scene if specified
        if (!m_initialSceneName.empty())
        {
            LoadScene(m_initialSceneName);
        }
        else if (!m_sceneRegistry.empty())
        {
            // Default to first registered scene if no initial scene specified
            auto firstScene = m_sceneRegistry.begin();
            LoadScene(firstScene->first);
        }

        std::cout << "Scene Manager Initialized Successfully!" << std::endl;
        std::cout << "=======================================" << std::endl;
    }

    void SceneManager::Run()
    {
        // Ensure initialization has occurred
        if (!m_core)
        {
            Initialize();
        }

        // Start the engine - this will run the main loop
        m_core->Run();

        // Engine stop called in Cleanup(), Cleanup called in scene manager destructor
        std::cout << "Scene Manager ended" << std::endl;
    }

    void SceneManager::LoadScene(const std::string& sceneName)
    {
        auto it = m_sceneRegistry.find(sceneName);
        if (it != m_sceneRegistry.end())
        {
            m_currentScene = it->second;
            m_currentSceneName = sceneName;
            m_core->SetActiveScene(m_currentScene);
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
        // If core is already initialized, load the scene immediately
        if (m_core)
        {
            LoadScene(sceneName);
        }
    }

    void SceneManager::Cleanup()
    {
        if (m_core)
        {
            m_core->Stop();
        }

        m_sceneRegistry.clear();
        m_currentScene.reset();
        
        std::cout << "Scene Manager Cleaned Up" << std::endl;
    }
}
