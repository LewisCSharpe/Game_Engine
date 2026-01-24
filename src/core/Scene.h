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
        virtual void Setup() = 0;
        void Start();
        virtual void Update(float deltaTime);
        virtual void UpdateUI(float deltaTime);
        void Draw();
        void Cleanup();
        
        // Scene state management
        virtual void Reset();
        void Restart();
        void Reload();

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
        
        void UpdateUIAnchors(int windowWidth, int windowHeight);
        void RecalculateUIAnchors(int windowWidth, int windowHeight);

        // Queries
        const std::vector<GameObjectPtr>& GetGameObjects() const;
        const std::vector<UIObjectPtr>& GetUIObjects() const;
        
        template<typename T>
        std::vector<GameObjectPtr> GetGameObjectsWithComponent() const;

        std::shared_ptr<Core> GetCore() const { return m_core.lock(); }
        CoreWeakPtr GetWeakCore() const { return m_core; }

        bool IsActive() const { return m_active; }
        void SetActive(bool active) { m_active = active; }
        bool IsSetup() const { return m_setup; }
        void MarkSetupComplete() { m_setup = true; }
        
        const glm::vec4& GetBackgroundColor() const { return m_backgroundColor; }
        void SetBackgroundColor(const glm::vec4& color) { m_backgroundColor = color; }
        
    protected:
        std::weak_ptr<Core> m_core;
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