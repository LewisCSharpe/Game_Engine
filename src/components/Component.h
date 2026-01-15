#pragma once

#include "Core.h"
#include "Entity.h"

namespace ENGINE
{
    /**
     * @brief Base Component class for all ECS components
     */
    class Component : public std::enable_shared_from_this<Component>
    {
    public:
        Component() = default;
        virtual ~Component() = default;

        // Lifecycle methods
        virtual void OnStart() {}
        virtual void OnUpdate(float deltaTime) {}
        virtual void OnDraw() {}
        virtual void OnDestroy() {}

        // Getters/Setters - work with Entity base class
        std::weak_ptr<Entity> GetParent() const { return m_parent; }
        void SetParent(std::weak_ptr<Entity> parent) { m_parent = parent; }

        bool IsAlive() const { return m_alive; }
        void Kill() { m_alive = false; }

        // Template helper for getting component type ID
        template<typename T>
        static ComponentTypeId GetTypeId()
        {
            return std::type_index(typeid(T));
        }

    private:
        std::weak_ptr<Entity> m_parent;
        bool m_alive = true;
    };
}

