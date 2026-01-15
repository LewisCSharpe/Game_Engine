#include "UITransformComponent.h"

namespace ENGINE
{
    UITransformComponent::UITransformComponent()
        : m_position(0.0f, 0.0f)
        , m_size(100.0f, 40.0f)
    {
    }

    UITransformComponent::UITransformComponent(const glm::vec2& position)
        : m_position(position)
        , m_size(100.0f, 40.0f)
    {
    }

    UITransformComponent::UITransformComponent(const glm::vec2& position, const glm::vec2& size)
        : m_position(position)
        , m_size(size)
    {
    }
}
