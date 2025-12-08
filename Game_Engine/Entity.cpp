#include "Entity.h"
#include "Component.h"

namespace ENGINE
{
    Entity::Entity()
        : m_isAlive(true)
        , m_name("UnnamedEntity")
    {
    }

    Entity::~Entity()
    {
        // Cleanup all components
        for (auto& componentPair : m_components)
        {
            componentPair.second->Cleanup();
        }
        m_components.clear();
    }

    void Entity::Update(float deltaTime)
    {
        for (auto& componentPair : m_components)
        {
            componentPair.second->Update(deltaTime);
        }
    }

    void Entity::Render()
    {
        for (auto& componentPair : m_components)
        {
            componentPair.second->Render();
        }
    }
}