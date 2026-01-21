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
    * UIObject class for all UI objects to inherit from,
    * with component support (separate from GameObject)
    */
    class UIObject : public Entity, public std::enable_shared_from_this<UIObject>
    {
    public:
        UIObject(CoreWeakPtr core, const std::string& name = "");
        virtual ~UIObject();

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

        // UIObject state
        void Kill();
        bool IsAlive() const { return m_alive; }

        // Core access
        std::shared_ptr<Core> GetCore() const { return m_core.lock(); }
        CoreWeakPtr GetWeakCore() const { return m_core; }

        // Name access
        const std::string& GetName() const { return m_name; }
        void SetName(const std::string& name) { m_name = name.empty() ? "UIObject" : name; }

    private:
        std::unordered_map<ComponentTypeId, ComponentPtr> m_components;
        std::weak_ptr<Core> m_core;
        bool m_alive = true;
        bool m_started = false;
        std::string m_name;
    };

    // Template implementations for UIObject
    template<typename T, typename... Args>
    std::shared_ptr<T> UIObject::AddComponent(Args&&... args)
    {
        // template error handling for incorrect type not derived from component
        static_assert(std::is_base_of<Component, T>::value, "T must be derived from Component");

        auto typeId = Component::GetTypeId<T>();
        if (m_components.find(typeId) != m_components.end())
        {
            // prevent duplicate components in uiobject
            std::cerr << "Warning: UIObject already has component of type " << typeid(T).name() << std::endl;
            return std::dynamic_pointer_cast<T>(m_components[typeId]);
        }

        auto component = std::make_shared<T>(std::forward<Args>(args)...);
        // Cast to Entity base class for SetParent
        std::shared_ptr<UIObject> self = shared_from_this();
        component->SetParent(std::static_pointer_cast<Entity>(self));

        m_components[typeId] = component;

        if (m_started)
        {
            component->OnStart();
        }

        return component;
    }

    template<typename T>
    std::shared_ptr<T> UIObject::GetComponent()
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
    bool UIObject::HasComponent() const
    {
        static_assert(std::is_base_of<Component, T>::value, "T must be derived from Component");

        return m_components.find(Component::GetTypeId<T>()) != m_components.end();
    }

    template<typename T>
    void UIObject::RemoveComponent()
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
