#pragma once

#include "Core.h"
#include "Component.h"
#include "Entity.h"
#include <memory>
#include <vector>
#include <unordered_map>

namespace ENGINE
{
    /**
     * @brief GameObject class for all game objects with component support
     */
    class GameObject : public Entity, public std::enable_shared_from_this<GameObject>
    {
    public:
        /**
         * @brief Construct GameObject
         */
        GameObject(CoreWeakPtr core, const std::string& name = "");
        virtual ~GameObject();

        /**
         * @brief Start GameObject lifecycle
         */
        virtual void Start();
        /**
         * @brief Update GameObject
         */
        virtual void Update(float deltaTime);
        /**
         * @brief Draw GameObject
         */
        virtual void Draw();
        /**
         * @brief Cleanup GameObject
         */
        virtual void OnDestroy();

        /**
         * @brief Add component to GameObject
         */
        template<typename T, typename... Args>
        std::shared_ptr<T> AddComponent(Args&&... args);

        /**
         * @brief Get component from GameObject
         */
        template<typename T>
        std::shared_ptr<T> GetComponent();

        /**
         * @brief Check if GameObject has component
         */
        template<typename T>
        bool HasComponent() const;

        /**
         * @brief Remove component from GameObject
         */
        template<typename T>
        void RemoveComponent();

        /**
         * @brief Mark GameObject as dead
         */
        void Kill();
        /**
         * @brief Check if GameObject is alive
         */
        bool IsAlive() const { return m_alive; }

        /**
         * @brief Get GameObject name
         */
        const std::string& GetName() const { return m_name; }
        /**
         * @brief Set GameObject name
         */
        void SetName(const std::string& name) { m_name = name.empty() ? "GameObject" : name; }

        /**
         * @brief Get GameObject tag
         */
        const std::string& GetTag() const { return m_tag; }
        /**
         * @brief Set GameObject tag
         */
        void SetTag(const std::string& tag) { m_tag = tag.empty() ? "Untagged" : tag; }

        /**
         * @brief Get core instance
         */
        std::shared_ptr<Core> GetCore() const { return m_core.lock(); }
        /**
         * @brief Get weak pointer to core
         */
        CoreWeakPtr GetWeakCore() const { return m_core; }

        /**
         * @brief Set parent GameObject
         */
        void SetParent(GameObjectPtr parent);
        /**
         * @brief Get parent GameObject
         */
        GameObjectPtr GetParent() const { return m_parent.lock(); }
        /**
         * @brief Get children GameObjects
         */
        const std::vector<GameObjectPtr>& GetChildren() const { return m_children; }
        /**
         * @brief Remove child GameObject
         */
        void RemoveChild(GameObjectPtr child);
        /**
         * @brief Check if GameObject is child of potential parent
         */
        bool IsChildOf(GameObjectPtr potentialParent) const;
        /**
         * @brief Get depth in hierarchy
         */
        int GetDepth() const;

    private:
        std::unordered_map<ComponentTypeId, ComponentPtr> m_components;
        std::weak_ptr<Core> m_core;
        bool m_alive = true;
        bool m_started = false;
        std::string m_name;
        std::string m_tag = "Untagged";

        std::weak_ptr<GameObject> m_parent;
        std::vector<GameObjectPtr> m_children;
    };

    /**
    * @brief Adds Component to Gameobject
    */
    template<typename T, typename... Args>
    std::shared_ptr<T> GameObject::AddComponent(Args&&... args)
    {
        // template error handling for incorrect type not derived from component
        static_assert(std::is_base_of<Component, T>::value, "T must be derived from Component");

        auto typeId = Component::GetTypeId<T>();
        if (m_components.find(typeId) != m_components.end())
        {
            // prevent duplicate components in gameobject
            std::cerr << "Warning: GameObject already has component of type " << typeid(T).name() << std::endl;
            return std::dynamic_pointer_cast<T>(m_components[typeId]);
        }

        auto component = std::make_shared<T>(std::forward<Args>(args)...);
        // Cast to Entity base class for SetParent
        std::shared_ptr<GameObject> self = shared_from_this();
        component->SetParent(std::static_pointer_cast<Entity>(self));

        m_components[typeId] = component;

        if (m_started)
        {
            component->OnStart();
        }

        return component;
    }
    /**
    * @brief Gets Component from Gameobject
    */
    template<typename T>
    std::shared_ptr<T> GameObject::GetComponent()
    {
        static_assert(std::is_base_of<Component, T>::value, "T must be derived from Component");

        auto typeId = Component::GetTypeId<T>();
        auto it = m_components.find(typeId);

        if (it != m_components.end())
        {
            return std::dynamic_pointer_cast<T>(it->second);
        }

        return nullptr;
    }
    /**
    * @brief Check has component in Gameobject
    */
    template<typename T>
    bool GameObject::HasComponent() const
    {
        static_assert(std::is_base_of<Component, T>::value, "T must be derived from Component");

        return m_components.find(Component::GetTypeId<T>()) != m_components.end();
    }
    /**
    * @brief Remove Component from Gamobject
    */
    template<typename T>
    void GameObject::RemoveComponent()
    {
        static_assert(std::is_base_of<Component, T>::value, "T must be derived from Component");

        auto typeId = Component::GetTypeId<T>();
        auto it = m_components.find(typeId);

        if (it != m_components.end())
        {
            it->second->OnDestroy();
            m_components.erase(it);
        }
    }
}