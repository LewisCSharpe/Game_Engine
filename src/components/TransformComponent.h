#pragma once

#include "Component.h"
#include <glm/glm.hpp>
#include <glm/ext.hpp>

namespace ENGINE
{
    /**
     * @brief Transform component for position, rotation, and scale
     */
    class TransformComponent : public Component
    {
    public:
        TransformComponent();
        TransformComponent(const glm::vec3& position);
        TransformComponent(const glm::vec3& position, const glm::vec3& rotation, const glm::vec3& scale);

        // Getters
        glm::vec3 GetPosition() const { return m_position; }
        glm::vec3 GetRotation() const { return m_rotation; }
        glm::vec3 GetScale() const { return m_scale; }
        glm::mat4 GetModelMatrix() const;

        // Setters
        void SetPosition(const glm::vec3& position) { m_position = position; }
        void SetRotation(const glm::vec3& rotation) { m_rotation = rotation; }
        void SetScale(const glm::vec3& scale) { m_scale = scale; }
        void SetScale(float scale) { m_scale = glm::vec3(scale); }

        // Transform operations
        void Move(const glm::vec3& movement) { m_position += movement; }
        void Rotate(const glm::vec3& rotation) { m_rotation += rotation; }
        void Scale(const glm::vec3& scale) { m_scale *= scale; }

    private:
        glm::vec3 m_position = glm::vec3(0.0f);
        glm::vec3 m_rotation = glm::vec3(0.0f);
        glm::vec3 m_scale = glm::vec3(1.0f);
    };
}