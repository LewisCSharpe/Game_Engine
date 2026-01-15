#pragma once

#include "Component.h"
#include <glm/glm.hpp>

namespace ENGINE
{
    /**
     * @brief 2D Transform component for UI positioning and sizing
     * Uses screen-space coordinates with bottom-left origin
     */
    class UITransformComponent : public Component
    {
    public:
        UITransformComponent();
        UITransformComponent(const glm::vec2& position);
        UITransformComponent(const glm::vec2& position, const glm::vec2& size);

        // Getters
        glm::vec2 GetPosition() const { return m_position; }
        glm::vec2 GetSize() const { return m_size; }

        // Setters
        void SetPosition(const glm::vec2& position) { m_position = position; }
        void SetSize(const glm::vec2& size) { m_size = size; }

        // Transform operations
        void Move(const glm::vec2& movement) { m_position += movement; }
        void SetSize(float width, float height) { m_size = glm::vec2(width, height); }

    private:
        glm::vec2 m_position = glm::vec2(0.0f);  // Bottom-left corner (screen-space)
        glm::vec2 m_size = glm::vec2(100.0f, 40.0f);  // Width and height
    };
}
