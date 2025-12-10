#pragma once

#include <memory>
#include <vector>
#include <typeindex>
#include <unordered_map>
#include <functional>
#include <algorithm>
#include <iostream>
#include <string>

namespace ENGINE
{
    // Forward declarations
    class Entity;
    class Component;

    // Smart pointer aliases
    using EntityPtr = std::shared_ptr<Entity>;
    using ComponentPtr = std::shared_ptr<Component>;

    // Component type ID
    using ComponentTypeId = std::type_index;

    /**
     * @brief Singleton core class managing the entire ECS system
     */
    class Core : public std::enable_shared_from_this<Core>
    {
    public:
        static std::shared_ptr<Core> Create();

        // Entity management
        EntityPtr CreateEntity();
        void AddEntity(EntityPtr entity);
        void RemoveEntity(EntityPtr entity);
        void RemoveDeadEntities();

        // System management
        void Start();
        void Update(float deltaTime);
        void Draw();

        // Core state
        bool IsRunning() const { return m_running; }
        void Stop() { m_running = false; }

        // Getters
        const std::vector<EntityPtr>& GetEntities() const { return m_entities; }

    private:
        Core();

        std::vector<EntityPtr> m_entities;
        std::vector<EntityPtr> m_entitiesToAdd;
        bool m_running = false;
        bool m_started = false;
    };

    using CorePtr = std::shared_ptr<Core>;
    using CoreWeakPtr = std::weak_ptr<Core>;
}
