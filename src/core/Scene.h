#pragma once

#include "Core.h"
#include "GameObject.h"
#include "UIObject.h"
#include <memory>
#include <vector>
#include <type_traits>
#include <glm/glm.hpp>

namespace ENGINE
{
    /**
     * @brief Base Scene class for managing GameObjects and UIObjects in a scene
     * Similar to Unity's scene system where each scene manages its own GameObjects and UIObjects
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
        std::string GenerateUniqueGameObjectName() const;

        // UIObject management
        UIObjectPtr CreateUIObject();
        void AddUIObject(UIObjectPtr uiObject);
        void RemoveUIObject(UIObjectPtr uiObject);
        void RemoveDeadUIObjects();
        std::string GenerateUniqueUIObjectName() const;
        
        // UI anchor system - update UI positions when window resizes
        void UpdateUIAnchors(int windowWidth, int windowHeight);
        // Recalculate anchor offsets from current positions (useful when switching window contexts)
        void RecalculateUIAnchors(int windowWidth, int windowHeight);

        // Queries
        const std::vector<GameObjectPtr>& GetGameObjects() const;
        const std::vector<UIObjectPtr>& GetUIObjects() const;
        
        template<typename T>
        std::vector<GameObjectPtr> GetGameObjectsWithComponent() const;

        // Core access
        std::shared_ptr<Core> GetCore() const { return m_core.lock(); }
        CoreWeakPtr GetWeakCore() const { return m_core; }

        // Scene state
        bool IsActive() const { return m_active; }
        void SetActive(bool active) { m_active = active; }
        bool IsSetup() const { return m_setup; }
        void MarkSetupComplete() { m_setup = true; }  // Made public for SceneSerializer
        
        // Background color
        const glm::vec4& GetBackgroundColor() const { return m_backgroundColor; }
        void SetBackgroundColor(const glm::vec4& color) { m_backgroundColor = color; }
        
    protected:

    protected:
        std::weak_ptr<Core> m_core;
        // Note: GameObjects are now managed by Core, not in Scene
        // Scenes add GameObjects to Core via Core::AddGameObject()
        // UIObjects are stored in Scene and loaded into UISystem by Core
        std::vector<UIObjectPtr> m_uiObjects;
        bool m_active = false;
        bool m_started = false;
        bool m_setup = false;
        glm::vec4 m_backgroundColor = glm::vec4(0.2f, 0.2f, 0.3f, 1.0f);  // Default background color
    };

    // Template implementation for GetGameObjectsWithComponent
    template<typename T>
    std::vector<GameObjectPtr> Scene::GetGameObjectsWithComponent() const
    {
        static_assert(std::is_base_of<Component, T>::value, "T must be derived from Component");
        
        std::vector<GameObjectPtr> result;
        // Use GetGameObjects() which returns Core's GameObjects
        const auto& gameObjects = GetGameObjects();
        for (const auto& gameObject : gameObjects)
        {
            if (gameObject->IsAlive() && gameObject->HasComponent<T>())
            {
                result.push_back(gameObject);
            }
        }
        return result;
    }
}