#include "UITransformComponent.h"
#include <algorithm>

namespace ENGINE
{
    UITransformComponent::UITransformComponent()
        : m_position(0.0f, 0.0f)
        , m_size(100.0f, 40.0f)
        , m_anchor(Anchor::TopLeft)
        , m_anchorOffset(0.0f, 0.0f)
        , m_anchorWindowWidth(0)
        , m_anchorWindowHeight(0)
    {
    }

    UITransformComponent::UITransformComponent(const glm::vec2& position)
        : m_position(position)
        , m_size(100.0f, 40.0f)
        , m_anchor(Anchor::TopLeft)
        , m_anchorOffset(0.0f, 0.0f)
        , m_anchorWindowWidth(0)
        , m_anchorWindowHeight(0)
    {
    }

    UITransformComponent::UITransformComponent(const glm::vec2& position, const glm::vec2& size)
        : m_position(position)
        , m_size(size)
        , m_anchor(Anchor::TopLeft)
        , m_anchorOffset(0.0f, 0.0f)
        , m_anchorWindowWidth(0)
        , m_anchorWindowHeight(0)
    {
    }

    void UITransformComponent::SetPosition(const glm::vec2& position)
    {
        m_position = position;
        // Update offset if anchor is already set
        if (m_anchorWindowWidth > 0 && m_anchorWindowHeight > 0)
        {
            glm::vec2 anchorPoint = CalculateAnchorPoint(m_anchor, m_anchorWindowWidth, m_anchorWindowHeight);
            m_anchorOffset = m_position - anchorPoint;
        }
    }

    glm::vec2 UITransformComponent::GetNormalizedAnchorOffset() const
    {
        if (m_anchorWindowWidth <= 0 || m_anchorWindowHeight <= 0)
        {
            return m_anchorOffset;  // No normalization possible
        }
        
        // Determine anchor type
        bool isCenterAnchor = (m_anchor == Anchor::Center);
        bool isTopBottomCenter = (m_anchor == Anchor::TopCenter || m_anchor == Anchor::BottomCenter);
        bool isLeftRightCenter = (m_anchor == Anchor::LeftCenter || m_anchor == Anchor::RightCenter);
        
        // Normalize offset to reference size
        float scaleX = static_cast<float>(REFERENCE_WIDTH) / static_cast<float>(m_anchorWindowWidth);
        float scaleY = static_cast<float>(REFERENCE_HEIGHT) / static_cast<float>(m_anchorWindowHeight);
        
        if (isCenterAnchor)
        {
            // Center: normalize both
            return glm::vec2(m_anchorOffset.x * scaleX, m_anchorOffset.y * scaleY);
        }
        else if (isTopBottomCenter)
        {
            // Top/Bottom center: normalize X only
            return glm::vec2(m_anchorOffset.x * scaleX, m_anchorOffset.y);
        }
        else if (isLeftRightCenter)
        {
            // Left/Right center: normalize Y only
            return glm::vec2(m_anchorOffset.x, m_anchorOffset.y * scaleY);
        }
        else
        {
            // Corner anchors: no normalization (pixel offset)
            return m_anchorOffset;
        }
    }

    void UITransformComponent::SetAnchor(Anchor anchor, int windowWidth, int windowHeight)
    {
        m_anchor = anchor;
        m_anchorWindowWidth = windowWidth;
        m_anchorWindowHeight = windowHeight;
        
        // Calculate offset from anchor point (in pixels)
        glm::vec2 anchorPoint = CalculateAnchorPoint(anchor, windowWidth, windowHeight);
        m_anchorOffset = m_position - anchorPoint;
    }

    void UITransformComponent::UpdatePositionFromAnchor(int windowWidth, int windowHeight)
    {
        if (windowWidth <= 0 || windowHeight <= 0)
        {
            return;
        }
        
        // If anchor was never set, set it now
        if (m_anchorWindowWidth <= 0 || m_anchorWindowHeight <= 0)
        {
            SetAnchor(m_anchor, windowWidth, windowHeight);
            return;
        }
        
        // Calculate new anchor point
        glm::vec2 newAnchorPoint = CalculateAnchorPoint(m_anchor, windowWidth, windowHeight);
        
        // Determine if this is a center anchor (scales proportionally) or edge anchor (maintains pixel distance)
        bool isCenterAnchor = (m_anchor == Anchor::Center);
        bool isTopBottomCenter = (m_anchor == Anchor::TopCenter || m_anchor == Anchor::BottomCenter);
        bool isLeftRightCenter = (m_anchor == Anchor::LeftCenter || m_anchor == Anchor::RightCenter);
        
        glm::vec2 scaledOffset = m_anchorOffset;
        
        if (isCenterAnchor)
        {
            // Center: scale both X and Y proportionally
            float scaleX = static_cast<float>(windowWidth) / static_cast<float>(m_anchorWindowWidth);
            float scaleY = static_cast<float>(windowHeight) / static_cast<float>(m_anchorWindowHeight);
            scaledOffset = glm::vec2(m_anchorOffset.x * scaleX, m_anchorOffset.y * scaleY);
        }
        else if (isTopBottomCenter)
        {
            // Top/Bottom center: scale X proportionally, maintain Y pixel distance
            float scaleX = static_cast<float>(windowWidth) / static_cast<float>(m_anchorWindowWidth);
            scaledOffset = glm::vec2(m_anchorOffset.x * scaleX, m_anchorOffset.y);
        }
        else if (isLeftRightCenter)
        {
            // Left/Right center: maintain X pixel distance, scale Y proportionally
            float scaleY = static_cast<float>(windowHeight) / static_cast<float>(m_anchorWindowHeight);
            scaledOffset = glm::vec2(m_anchorOffset.x, m_anchorOffset.y * scaleY);
        }
        // For corner anchors (TopLeft, TopRight, BottomLeft, BottomRight), use offset directly (no scaling)
        
        // Update position
        m_position = newAnchorPoint + scaledOffset;
        
        // Note: We do NOT update m_anchorWindowWidth/Height here
        // The stored window size should remain the original size when anchor was set
        // This allows proper scaling when switching between different window sizes
    }

    glm::vec2 UITransformComponent::CalculateAnchorPoint(Anchor anchor, int windowWidth, int windowHeight) const
    {
        float x = 0.0f;
        float y = 0.0f;
        
        switch (anchor)
        {
        case Anchor::TopLeft:
            x = 0.0f;
            y = static_cast<float>(windowHeight);
            break;
        case Anchor::TopCenter:
            x = static_cast<float>(windowWidth) * 0.5f;
            y = static_cast<float>(windowHeight);
            break;
        case Anchor::TopRight:
            x = static_cast<float>(windowWidth);
            y = static_cast<float>(windowHeight);
            break;
        case Anchor::LeftCenter:
            x = 0.0f;
            y = static_cast<float>(windowHeight) * 0.5f;
            break;
        case Anchor::Center:
            x = static_cast<float>(windowWidth) * 0.5f;
            y = static_cast<float>(windowHeight) * 0.5f;
            break;
        case Anchor::RightCenter:
            x = static_cast<float>(windowWidth);
            y = static_cast<float>(windowHeight) * 0.5f;
            break;
        case Anchor::BottomLeft:
            x = 0.0f;
            y = 0.0f;
            break;
        case Anchor::BottomCenter:
            x = static_cast<float>(windowWidth) * 0.5f;
            y = 0.0f;
            break;
        case Anchor::BottomRight:
            x = static_cast<float>(windowWidth);
            y = 0.0f;
            break;
        }
        
        return glm::vec2(x, y);
    }

    void UITransformComponent::RecalculateAnchorOffset(int windowWidth, int windowHeight)
    {
        if (windowWidth <= 0 || windowHeight <= 0)
        {
            return;
        }
        
        // Recalculate offset from current position
        glm::vec2 anchorPoint = CalculateAnchorPoint(m_anchor, windowWidth, windowHeight);
        m_anchorOffset = m_position - anchorPoint;
        m_anchorWindowWidth = windowWidth;
        m_anchorWindowHeight = windowHeight;
    }

    void UITransformComponent::RestoreAnchorState(Anchor anchor, const glm::vec2& offset, int windowWidth, int windowHeight)
    {
        if (windowWidth <= 0 || windowHeight <= 0)
        {
            return;
        }
        
        // Restore anchor state
        // The offset saved is normalized to REFERENCE_SIZE (except corner anchors which are pixels)
        // We restore with reference size as the anchor window size
        m_anchor = anchor;
        m_anchorOffset = offset;
        m_anchorWindowWidth = REFERENCE_WIDTH;
        m_anchorWindowHeight = REFERENCE_HEIGHT;
        
        // Now update position to current window size
        // This will properly scale the offset based on anchor type
        UpdatePositionFromAnchor(windowWidth, windowHeight);
    }
}
