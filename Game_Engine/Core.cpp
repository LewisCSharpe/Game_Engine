#include "Core.h"
#include "Entity.h"
#include "TimeManager.h"
#include <algorithm>

namespace ENGINE
{
    // Implementation
    Core::Core() = default;

    std::shared_ptr<Core> Core::Create()
    {
        return std::shared_ptr<Core>(new Core());
    }

    EntityPtr Core::CreateEntity()
    {
        auto entity = std::make_shared<Entity>(weak_from_this());
        AddEntity(entity);
        return entity;
    }

    void Core::AddEntity(EntityPtr entity)
    {
        m_entitiesToAdd.push_back(entity);
    }

    void Core::RemoveEntity(EntityPtr entity)
    {
        entity->Kill();
    }

    void Core::RemoveDeadEntities()
    {
        m_entities.erase(
            std::remove_if(m_entities.begin(), m_entities.end(),
                [](const EntityPtr& entity) {
                    return !entity->IsAlive();
                }),
            m_entities.end()
        );
    }

    void Core::Start()
    {
        if (m_started) return;

        // Add pending entities
        for (auto& entity : m_entitiesToAdd)
        {
            m_entities.push_back(entity);
        }
        m_entitiesToAdd.clear();

        // Start all entities
        for (auto& entity : m_entities)
        {
            entity->Start();
        }

        m_started = true;
        m_running = true;
    }

    void Core::Update(float deltaTime)
    {
        if (!m_running) return;

        TimeManager::GetInstance().Update(deltaTime);

        // Add pending entities
        for (auto& entity : m_entitiesToAdd)
        {
            m_entities.push_back(entity);
            if (m_started)
            {
                entity->Start();
            }
        }
        m_entitiesToAdd.clear();

        // Update all alive entities
        for (auto& entity : m_entities)
        {
            if (entity->IsAlive())
            {
                entity->Update(deltaTime);
            }
        }

        // Remove dead entities
        RemoveDeadEntities();
    }

    void Core::Draw()
    {
        if (!m_running) return;

        for (auto& entity : m_entities)
        {
            if (entity->IsAlive())
            {
                entity->Draw();
            }
        }
    }
}