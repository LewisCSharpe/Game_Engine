#include "Component.h"
#include "Entity.h"

namespace ENGINE
{
    Component::Component(std::shared_ptr<Entity> entity)
        : m_entity(entity)
        , m_isAlive(true)
    {
    }

    Component::~Component()
    {
        Cleanup();
    }

    std::shared_ptr<Entity> Component::GetEntity() const
    {
        return m_entity.lock();
    }
}