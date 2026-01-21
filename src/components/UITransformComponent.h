#pragma once

#include "Component.h"
#include <glm/glm.hpp>

namespace ENGINE
{
    /**
     * @brief 2D Transform component for UI positioning and sizing
     * Uses screen-space coordinates with bottom-left origin
     * Supports anchoring to maintain relative positions on window resize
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
        UITransformComponent(const glm::vec2& position);
        UITransformComponent(const glm::vec2& position, const glm::vec2& size);

        // Getters
        glm::vec2 GetPosition() const { return m_position; }
        glm::vec2 GetSize() const { return m_size; }
        Anchor GetAnchor() const { return m_anchor; }
        glm::vec2 GetAnchorOffset() const { return m_anchorOffset; }
        // Get normalized offset for saving (normalized to reference size)
        glm::vec2 GetNormalizedAnchorOffset() const;

        // Setters
        void SetPosition(const glm::vec2& position);
        void SetSize(const glm::vec2& size) { m_size = size; }
        
        // Anchor system
        // Set anchor point and calculate offset from current position
        void SetAnchor(Anchor anchor, int windowWidth, int windowHeight);
        // Update position based on anchor when window resizes
        void UpdatePositionFromAnchor(int windowWidth, int windowHeight);
        // Recalculate anchor offset from current position (useful when switching window contexts)
        void RecalculateAnchorOffset(int windowWidth, int windowHeight);
        // Restore anchor state with saved offset (for loading from file)
        void RestoreAnchorState(Anchor anchor, const glm::vec2& offset, int windowWidth, int windowHeight);

        // Transform operations
        void Move(const glm::vec2& movement) { m_position += movement; }
        void SetSize(float width, float height) { m_size = glm::vec2(width, height); }

    private:
        // Fixed reference size for normalizing offsets when saving/loading
        static constexpr int REFERENCE_WIDTH = 1280;
        static constexpr int REFERENCE_HEIGHT = 720;
        
        glm::vec2 m_position = glm::vec2(0.0f);  // Bottom-left corner (screen-space)
        glm::vec2 m_size = glm::vec2(100.0f, 40.0f);  // Width and height
        
        // Anchor system
        Anchor m_anchor = Anchor::TopLeft;  // Default anchor
        glm::vec2 m_anchorOffset = glm::vec2(0.0f);  // Offset from anchor point (pixels for edge anchors, normalized for center)
        int m_anchorWindowWidth = 0;   // Window size when anchor was set (used for scaling)
        int m_anchorWindowHeight = 0;
        
        // Helper to calculate anchor point position (public for serialization)
        glm::vec2 CalculateAnchorPoint(Anchor anchor, int windowWidth, int windowHeight) const;
    };
}
