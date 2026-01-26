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

        /**
         * @brief Called when component is added to entity
         */
        virtual void OnStart() {}
        /**
         * @brief Called every frame
         */
        virtual void OnUpdate(float deltaTime) {}
        /**
         * @brief Called during render phase
         */
        virtual void OnDraw() {}
        /**
         * @brief Called when component is removed from entity
         */
        virtual void OnDestroy() {}

        /**
         * @brief Get parent entity
         */
        std::weak_ptr<Entity> GetParent() const { return m_parent; }
        /**
         * @brief Set parent entity
         */
        void SetParent(std::weak_ptr<Entity> parent) { m_parent = parent; }

        /**
         * @brief Check if component is alive
         */
        bool IsAlive() const { return m_alive; }
        /**
         * @brief Mark component as dead
         */
        void Kill() { m_alive = false; }

        /**
         * @brief Get component type ID
         */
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

