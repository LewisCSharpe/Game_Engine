#pragma once

#include <memory>
#include <iostream>

namespace ENGINE
{
    // Forward declaration
    class Entity;

    class Component
    {
    public:
        Component(std::shared_ptr<Entity> entity);
        virtual ~Component();

        // Virtual methods
        virtual void Start() {}
        virtual void Update(float deltaTime) {}
        virtual void Render() {}
        virtual void Cleanup() {}

        // Getters
        std::shared_ptr<Entity> GetEntity() const;
        bool IsAlive() const { return m_isAlive; }
        void Kill() { m_isAlive = false; }

    protected:
        bool m_isAlive;
        std::weak_ptr<Entity> m_entity;
    };
}