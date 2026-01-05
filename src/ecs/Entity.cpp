#include "Entity.h"

namespace ENGINE
{
    Entity::Entity(CoreWeakPtr core) : m_core(core)
    {
    }

    Entity::~Entity()
    {
        OnDestroy();
    }

    void Entity::Start()
    {
        if (m_started) return;

        for (auto& [typeId, component] : m_components)
        {
            component->OnStart();
        }

        m_started = true;
    }

    void Entity::Update(float deltaTime)
    {
        for (auto& [typeId, component] : m_components)
        {
            if (component->IsAlive())
            {
                component->OnUpdate(deltaTime);
            }
        }
    }

    void Entity::Draw()
    {
        for (auto& [typeId, component] : m_components)
        {
            if (component->IsAlive())
            {
                component->OnDraw();
            }
        }
    }

    void Entity::OnDestroy()
    {
        for (auto& [typeId, component] : m_components)
        {
            component->OnDestroy();
        }
        m_components.clear();
    }

    void Entity::Kill()
    {
        m_alive = false;
    }
}