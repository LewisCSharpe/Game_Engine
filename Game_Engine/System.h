#pragma once

#include <memory>
#include <vector>
#include <algorithm>
#include <iostream>
#include "Entity.h"  // Include Entity.h for templates

namespace ENGINE
{
    class System
    {
    public:
        System() = default;
        virtual ~System() = default;

        virtual void Initialize() { std::cout << "System Initialized" << std::endl; }
        virtual void Update(float deltaTime) = 0;
        virtual void Render() {}
        virtual void Shutdown() { std::cout << "System Shutdown" << std::endl; }

        // Entity Management
        void AddEntity(std::shared_ptr<Entity> entity);
        void RemoveEntity(std::shared_ptr<Entity> entity);
        bool HasEntity(std::shared_ptr<Entity> entity) const;

        // Template method - implementation MUST be in header
        template<typename T>
        bool EntityHasComponent(std::shared_ptr<Entity> entity) const
        {
            if (!entity) return false;
            return entity->template HasComponent<T>();
        }

    protected:
        std::vector<std::shared_ptr<Entity>> m_entities;
    };
}