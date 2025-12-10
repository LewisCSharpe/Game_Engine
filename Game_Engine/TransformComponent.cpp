#include "TransformComponent.h"

namespace ENGINE
{
    TransformComponent::TransformComponent() = default;

    TransformComponent::TransformComponent(const glm::vec3& position)
        : m_position(position)
    {
    }

    TransformComponent::TransformComponent(const glm::vec3& position, const glm::vec3& rotation, const glm::vec3& scale)
        : m_position(position), m_rotation(rotation), m_scale(scale)
    {
    }

    glm::mat4 TransformComponent::GetModelMatrix() const
    {
        glm::mat4 model = glm::mat4(1.0f);
        model = glm::translate(model, m_position);
        model = glm::rotate(model, glm::radians(m_rotation.x), glm::vec3(1, 0, 0));
        model = glm::rotate(model, glm::radians(m_rotation.y), glm::vec3(0, 1, 0));
        model = glm::rotate(model, glm::radians(m_rotation.z), glm::vec3(0, 0, 1));
        model = glm::scale(model, m_scale);
        return model;
    }
}