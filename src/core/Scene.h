#pragma once

#include "Core.h"
#include "GameObject.h"
#include <memory>
#include <vector>
#include <type_traits>

namespace ENGINE
{
    /**
     * @brief Base Scene class for managing GameObjects in a scene
     * Similar to Unity's scene system where each scene manages its own GameObjects
     */
    class Scene
    {
    public:
        Scene(CoreWeakPtr core);
        virtual ~Scene();

        // Scene lifecycle
        virtual void Setup() = 0;  // Override to set up scene GameObjects (called after resources are loaded)
        void Start();              // Start all GameObjects in the scene
        virtual void Update(float deltaTime);  // Can be overridden for scene-specific update logic
        virtual void UpdateUI(float deltaTime);  // Called even when paused - override for UI updates
        void Draw();
        void Cleanup();            // Clean up all GameObjects
        
        // Scene state management
        virtual void Reset();       // Reset scene state without destroying GameObjects (for restarting)
        void Restart();             // Reset then start the scene (full restart)
        void Reload();              // Cleanup and re-setup the scene (recreates GameObjects with original state)

        // GameObject management
        GameObjectPtr CreateGameObject();
        void AddGameObject(GameObjectPtr gameObject);
        void RemoveGameObject(GameObjectPtr gameObject);
        void RemoveDeadGameObjects();

        // Queries
        const std::vector<GameObjectPtr>& GetGameObjects() const { return m_gameObjects; }
        
        template<typename T>
        std::vector<GameObjectPtr> GetGameObjectsWithComponent() const;

        // Core access
        std::shared_ptr<Core> GetCore() const { return m_core.lock(); }
        CoreWeakPtr GetWeakCore() const { return m_core; }

        // Scene state
        bool IsActive() const { return m_active; }
        void SetActive(bool active) { m_active = active; }
        bool IsSetup() const { return m_setup; }
        
    protected:
        void MarkSetupComplete() { m_setup = true; }

    protected:
        std::weak_ptr<Core> m_core;
        std::vector<GameObjectPtr> m_gameObjects;
        std::vector<GameObjectPtr> m_gameObjectsToAdd;
        bool m_active = false;
        bool m_started = false;
        bool m_setup = false;
    };

    // Template implementation for GetGameObjectsWithComponent
    template<typename T>
    std::vector<GameObjectPtr> Scene::GetGameObjectsWithComponent() const
    {
        static_assert(std::is_base_of<Component, T>::value, "T must be derived from Component");
        
        std::vector<GameObjectPtr> result;
        for (const auto& gameObject : m_gameObjects)
        {
            if (gameObject->IsAlive() && gameObject->HasComponent<T>())
            {
                result.push_back(gameObject);
            }
        }
        return result;
    }
}