#pragma once

#include "Component.h"
#include <glm/glm.hpp>

namespace ENGINE
{
    /**
     * @brief 2D Transform component for UI positioning and sizing
     */
    class UITransformComponent : public Component
    {
    public:
        enum class Anchor
        {
            TopLeft,
            TopCenter,
            TopRight,
            LeftCenter,
            Center,
            RightCenter,
            BottomLeft,
            BottomCenter,
            BottomRight
        };

        UITransformComponent();
        /**
         * @brief Construct UI transform with position
         */
        UITransformComponent(const glm::vec2& position);
        /**
         * @brief Construct UI transform with position and size
         */
        UITransformComponent(const glm::vec2& position, const glm::vec2& size);

        /**
         * @brief Get position
         */
        glm::vec2 GetPosition() const { return m_position; }
        /**
         * @brief Get size
         */
        glm::vec2 GetSize() const { return m_size; }
        /**
         * @brief Get anchor point
         */
        Anchor GetAnchor() const { return m_anchor; }
        /**
         * @brief Get anchor offset
         */
        glm::vec2 GetAnchorOffset() const { return m_anchorOffset; }
        /**
         * @brief Get normalized anchor offset
         */
        glm::vec2 GetNormalizedAnchorOffset() const;

        /**
         * @brief Set position
         */
        void SetPosition(const glm::vec2& position);
        /**
         * @brief Set size
         */
        void SetSize(const glm::vec2& size) { m_size = size; }
        
        /**
         * @brief Set anchor point and calculate offset
         */
        void SetAnchor(Anchor anchor, int windowWidth, int windowHeight);
        /**
         * @brief Update position based on anchor when window resizes
         */
        void UpdatePositionFromAnchor(int windowWidth, int windowHeight);
        /**
         * @brief Recalculate anchor offset from current position
         */
        void RecalculateAnchorOffset(int windowWidth, int windowHeight);
        /**
         * @brief Restore anchor state with saved offset
         */
        void RestoreAnchorState(Anchor anchor, const glm::vec2& offset, int windowWidth, int windowHeight);

        /**
         * @brief Move position by offset
         */
        void Move(const glm::vec2& movement) { m_position += movement; }
        /**
         * @brief Set size by width and height
         */
        void SetSize(float width, float height) { m_size = glm::vec2(width, height); }

    private:
        // fixed reference size for normalizing offsets when saving/loading
        static constexpr int REFERENCE_WIDTH = 1280;
        static constexpr int REFERENCE_HEIGHT = 720;
        
        glm::vec2 m_position = glm::vec2(0.0f);
        glm::vec2 m_size = glm::vec2(100.0f, 40.0f);  
        
        // Anchor system
        Anchor m_anchor = Anchor::TopLeft; 
        glm::vec2 m_anchorOffset = glm::vec2(0.0f);  // Offset from anchor point (pixels for edge anchors, normalized for center)
        int m_anchorWindowWidth = 0;  
        int m_anchorWindowHeight = 0;
        
        /**
         * @brief Helper to calculate anchor point position (public for serialization)
         */
        glm::vec2 CalculateAnchorPoint(Anchor anchor, int windowWidth, int windowHeight) const;
    };
}
