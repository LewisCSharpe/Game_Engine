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
     */
    class Scene
    {
    public:
        /**
         * @brief Construct scene
         */
        Scene(CoreWeakPtr core);
        virtual ~Scene();

        /**
         * @brief Setup scene
         */
        virtual void Setup() = 0;
        /**
         * @brief Start scene
         */
        void Start();
        /**
         * @brief Update scene
         */
        virtual void Update(float deltaTime);
        /**
         * @brief Update UI objects
         */
        virtual void UpdateUI(float deltaTime);
        /**
         * @brief Draw scene
         */
        void Draw();
        /**
         * @brief Cleanup scene
         */
        void Cleanup();
        
        /**
         * @brief Reset scene state
         */
        virtual void Reset();
        /**
         * @brief Restart scene
         */
        void Restart();
        /**
         * @brief Reload scene
         */
        void Reload();

        /**
         * @brief Create new GameObject
         */
        GameObjectPtr CreateGameObject();
        /**
         * @brief Add GameObject to scene
         */
        void AddGameObject(GameObjectPtr gameObject);
        /**
         * @brief Remove GameObject from scene
         */
        void RemoveGameObject(GameObjectPtr gameObject);
        /**
         * @brief Remove all dead GameObjects
         */
        void RemoveDeadGameObjects();
        /**
         * @brief Generate unique GameObject name
         */
        std::string GenerateUniqueGameObjectName() const;

        /**
         * @brief Create new UIObject
         */
        UIObjectPtr CreateUIObject();
        /**
         * @brief Add UIObject to scene
         */
        void AddUIObject(UIObjectPtr uiObject);
        /**
         * @brief Remove UIObject from scene
         */
        void RemoveUIObject(UIObjectPtr uiObject);
        /**
         * @brief Remove all dead UIObjects
         */
        void RemoveDeadUIObjects();
        /**
         * @brief Generate unique UIObject name
         */
        std::string GenerateUniqueUIObjectName() const;
        
        /**
         * @brief Update UI anchor positions
         */
        void UpdateUIAnchors(int windowWidth, int windowHeight);
        /**
         * @brief Recalculate UI anchor positions
         */
        void RecalculateUIAnchors(int windowWidth, int windowHeight);

        /**
         * @brief Get all GameObjects
         */
        const std::vector<GameObjectPtr>& GetGameObjects() const;
        /**
         * @brief Get all UIObjects
         */
        const std::vector<UIObjectPtr>& GetUIObjects() const;
        
        /**
         * @brief Get GameObjects with specific component
         */
        template<typename T>
        std::vector<GameObjectPtr> GetGameObjectsWithComponent() const;

        /**
         * @brief Get core instance
         */
        std::shared_ptr<Core> GetCore() const { return m_core.lock(); }
        /**
         * @brief Get weak pointer to core
         */
        CoreWeakPtr GetWeakCore() const { return m_core; }

        /**
         * @brief Check if scene is active
         */
        bool IsActive() const { return m_active; }
        /**
         * @brief Set scene active state
         */
        void SetActive(bool active) { m_active = active; }
        /**
         * @brief Check if scene is setup
         */
        bool IsSetup() const { return m_setup; }
        /**
         * @brief Mark scene setup as complete
         */
        void MarkSetupComplete() { m_setup = true; }
        
        /**
         * @brief Get background color
         */
        const glm::vec4& GetBackgroundColor() const { return m_backgroundColor; }
        /**
         * @brief Set background color
         */
        void SetBackgroundColor(const glm::vec4& color) { m_backgroundColor = color; }
        
    protected:
        std::weak_ptr<Core> m_core;
        std::vector<UIObjectPtr> m_uiObjects;
        bool m_active = false;
        bool m_started = false;
        bool m_setup = false;
        glm::vec4 m_backgroundColor = glm::vec4(0.2f, 0.2f, 0.3f, 1.0f);  // Default background color
    };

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