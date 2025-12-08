#pragma once

#include <memory>
#include <unordered_map>
#include <typeindex>
#include <stdexcept>
#include <iostream>
#include <string>

namespace ENGINE
{
    // Forward declaration
    class Component;

    class Entity : public std::enable_shared_from_this<Entity>
    {
    public:
        Entity();
        virtual ~Entity();

        // Component Management
        template<typename T, typename... Args>
        std::shared_ptr<T> AddComponent(Args&&... args);

        template<typename T>
        std::shared_ptr<T> GetComponent();

        template<typename T>
        bool HasComponent() const;

        template<typename T>
        void RemoveComponent();

        // Entity State
        void Kill() { m_isAlive = false; }
        bool IsAlive() const { return m_isAlive; }

        // Update/Render
        virtual void Update(float deltaTime);
        virtual void Render();

        // Getters
        const std::string& GetName() const { return m_name; }
        void SetName(const std::string& name) { m_name = name; }

    private:
        bool m_isAlive;
        std::string m_name;
        std::unordered_map<std::type_index, std::shared_ptr<Component>> m_components;
    };

    // Template Implementation
    template<typename T, typename... Args>
    std::shared_ptr<T> Entity::AddComponent(Args&&... args)
    {
        // Check if component already exists
        if (HasComponent<T>())
        {
            std::cout << "Warning: Component already exists on entity " << m_name << std::endl;
            return GetComponent<T>();
        }

        auto component = std::make_shared<T>(shared_from_this(), std::forward<Args>(args)...);
        m_components[typeid(T)] = component;
        return component;
    }

    template<typename T>
    std::shared_ptr<T> Entity::GetComponent()
    {
        auto it = m_components.find(typeid(T));
        if (it != m_components.end())
        {
            return std::static_pointer_cast<T>(it->second);
        }
        return nullptr;
    }

    template<typename T>
    bool Entity::HasComponent() const
    {
        return m_components.find(typeid(T)) != m_components.end();
    }

    template<typename T>
    void Entity::RemoveComponent()
    {
        auto it = m_components.find(typeid(T));
        if (it != m_components.end())
        {
            m_components.erase(it);
        }
    }
}