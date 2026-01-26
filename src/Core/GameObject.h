#pragma once

#include "Core.h"
#include "Component.h"
#include "Entity.h"
#include <memory>
#include <vector>
#include <unordered_map>

namespace ENGINE
{
    /*
    * Abstract GameObject class for all game objects to inherit from with component support
    */
    class GameObject : public Entity, public std::enable_shared_from_this<GameObject>
    {
    public:
        GameObject(CoreWeakPtr core, const std::string& name = "");
        virtual ~GameObject();

        // Lifecycle methods
        virtual void Start();
        virtual void Update(float deltaTime);
        virtual void Draw();
        virtual void OnDestroy();

        // Component management
        template<typename T, typename... Args>
        std::shared_ptr<T> AddComponent(Args&&... args);

        template<typename T>
        std::shared_ptr<T> GetComponent();

        template<typename T>
        bool HasComponent() const;

        template<typename T>
        void RemoveComponent();

        // GameObject state
        void Kill();
        bool IsAlive() const { return m_alive; }

        // Name management
        const std::string& GetName() const { return m_name; }
        void SetName(const std::string& name) { m_name = name.empty() ? "GameObject" : name; }

        // Tag management
        const std::string& GetTag() const { return m_tag; }
        void SetTag(const std::string& tag) { m_tag = tag.empty() ? "Untagged" : tag; }

        // Core access
        std::shared_ptr<Core> GetCore() const { return m_core.lock(); }
        CoreWeakPtr GetWeakCore() const { return m_core; }

        // Parent/Child hierarchy management
        void SetParent(GameObjectPtr parent);
        GameObjectPtr GetParent() const { return m_parent.lock(); }
        const std::vector<GameObjectPtr>& GetChildren() const { return m_children; }
        void RemoveChild(GameObjectPtr child);
        bool IsChildOf(GameObjectPtr potentialParent) const;
        int GetDepth() const;  // Get depth in hierarchy (0 = root)

    private:
        std::unordered_map<ComponentTypeId, ComponentPtr> m_components;
        std::weak_ptr<Core> m_core;
        bool m_alive = true;
        bool m_started = false;
        std::string m_name;
        std::string m_tag = "Untagged";

        // Parent/Child hierarchy
        std::weak_ptr<GameObject> m_parent;
        std::vector<GameObjectPtr> m_children;
    };

    // Template implementations for GameObject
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

    template<typename T>
    bool GameObject::HasComponent() const
    {
        static_assert(std::is_base_of<Component, T>::value, "T must be derived from Component");

        return m_components.find(Component::GetTypeId<T>()) != m_components.end();
    }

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