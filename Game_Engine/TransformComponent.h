#pragma once

#include "Component.h"
#include <glm/glm.hpp>
#include <glm/ext.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace ENGINE
{
    class TransformComponent : public Component
    {
    public:
        TransformComponent(std::shared_ptr<Entity> entity);
        TransformComponent(std::shared_ptr<Entity> entity, const glm::vec3& position);

        // Setters
        void SetPosition(const glm::vec3& position) { m_position = position; }
        void SetRotation(const glm::vec3& rotation) { m_rotation = rotation; }
        void SetScale(const glm::vec3& scale) { m_scale = scale; }
        void SetScale(float scale) { m_scale = glm::vec3(scale); }

        void Move(const glm::vec3& movement) { m_position += movement; }
        void Rotate(const glm::vec3& rotation) { m_rotation += rotation; }

        // Getters
        glm::vec3 GetPosition() const { return m_position; }
        glm::vec3 GetRotation() const { return m_rotation; }
        glm::vec3 GetScale() const { return m_scale; }

        glm::mat4 GetModelMatrix() const;

    private:
        glm::vec3 m_position;
        glm::vec3 m_rotation;
        glm::vec3 m_scale;
    };
}