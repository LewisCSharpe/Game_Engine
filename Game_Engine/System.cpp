#include "System.h"

namespace ENGINE
{
    void System::AddEntity(std::shared_ptr<Entity> entity)
    {
        if (entity && !HasEntity(entity))
        {
            m_entities.push_back(entity);
        }
    }

    void System::RemoveEntity(std::shared_ptr<Entity> entity)
    {
        auto it = std::find(m_entities.begin(), m_entities.end(), entity);
        if (it != m_entities.end())
        {
            m_entities.erase(it);
        }
    }

    bool System::HasEntity(std::shared_ptr<Entity> entity) const
    {
        return std::find(m_entities.begin(), m_entities.end(), entity) != m_entities.end();
    }
}