#include "Scene.h"

namespace ENGINE
{
    Scene::Scene(CoreWeakPtr core) : m_core(core), m_setup(false)
    {
    }

    Scene::~Scene()
    {
        Cleanup();
    }

    void Scene::Start()
    {
        if (m_started) return;

        // Add pending game objects
        for (auto& gameObject : m_gameObjectsToAdd)
        {
            m_gameObjects.push_back(gameObject);
        }
        m_gameObjectsToAdd.clear();

        // Start all game objects
        for (auto& gameObject : m_gameObjects)
        {
            gameObject->Start();
        }

        m_started = true;
    }

    void Scene::Update(float deltaTime)
    {
        // Add pending game objects
        for (auto& gameObject : m_gameObjectsToAdd)
        {
            m_gameObjects.push_back(gameObject);
            if (m_started)
            {
                gameObject->Start();
            }
        }
        m_gameObjectsToAdd.clear();

        // Update all alive game objects
        for (auto& gameObject : m_gameObjects)
        {
            if (gameObject->IsAlive())
            {
                gameObject->Update(deltaTime);
            }
        }

        // Remove dead game objects
        RemoveDeadGameObjects();
    }

    void Scene::UpdateUI(float deltaTime)
    {
        // Default implementation does nothing
        // Override in derived scenes to update UI elements even when paused
    }

    void Scene::Draw()
    {
        // Drawing is handled by RenderSystem, but we can add scene-specific drawing logic here if needed
    }

    void Scene::Cleanup()
    {
        // Cleanup all game objects
        for (auto& gameObject : m_gameObjects)
        {
            gameObject->OnDestroy();
        }
        m_gameObjects.clear();
        m_gameObjectsToAdd.clear();
        m_started = false;
        m_setup = false;
    }

    GameObjectPtr Scene::CreateGameObject()
    {
        auto gameObject = std::make_shared<GameObject>(m_core);
        AddGameObject(gameObject);
        return gameObject;
    }

    void Scene::AddGameObject(GameObjectPtr gameObject)
    {
        m_gameObjectsToAdd.push_back(gameObject);
    }

    void Scene::RemoveGameObject(GameObjectPtr gameObject)
    {
        gameObject->Kill();
    }

    void Scene::RemoveDeadGameObjects()
    {
        m_gameObjects.erase(
            std::remove_if(m_gameObjects.begin(), m_gameObjects.end(),
                [](const GameObjectPtr& gameObject) {
                    return !gameObject->IsAlive();
                }),
            m_gameObjects.end()
        );
    }

    void Scene::Reset()
    {
        // Reset scene state without destroying GameObjects
        // This allows the scene to be restarted from the beginning
        m_started = false;
        // Note: We don't clear GameObjects here - they remain in the scene
        // but will be restarted when Start() is called again
        // m_setup remains true since resources are still loaded
    }

    void Scene::Restart()
    {
        // Reset scene state then start it fresh
        Reset();
        Start();
    }

    void Scene::Reload()
    {
        // CRITICAL: Reset scene-specific state first (like rotation, custom state, etc.)
        // This ensures all scene state is fresh before recreating GameObjects
        Reset();
        
        // Cleanup and re-setup the scene to restore original GameObject state
        // This is useful when returning to editor mode to restore original transforms
        Cleanup();
        auto core = m_core.lock();
        if (core)
        {
            // Core should be initialized if we're calling Reload (it's called during runtime)
            Setup();
            // Don't call Start() here - that will be called when needed
        }
    }
}