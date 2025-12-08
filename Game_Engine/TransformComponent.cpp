#include "TransformComponent.h"

namespace ENGINE
{
    TransformComponent::TransformComponent(std::shared_ptr<Entity> entity)
        : Component(entity)
        , m_position(0.0f)
        , m_rotation(0.0f)
        , m_scale(1.0f)
    {
    }

    TransformComponent::TransformComponent(std::shared_ptr<Entity> entity, const glm::vec3& position)
        : Component(entity)
        , m_position(position)
        , m_rotation(0.0f)
        , m_scale(1.0f)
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