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
            return m_anchorOffset;  
        }
        
        // determine anchor type
        bool isCenterAnchor = (m_anchor == Anchor::Center);
        bool isTopBottomCenter = (m_anchor == Anchor::TopCenter || m_anchor == Anchor::BottomCenter);
        bool isLeftRightCenter = (m_anchor == Anchor::LeftCenter || m_anchor == Anchor::RightCenter);
        
        // normalize offset to reference size
        float scaleX = static_cast<float>(REFERENCE_WIDTH) / static_cast<float>(m_anchorWindowWidth);
        float scaleY = static_cast<float>(REFERENCE_HEIGHT) / static_cast<float>(m_anchorWindowHeight);
        
        if (isCenterAnchor)
        {
            // Center normalize both
            return glm::vec2(m_anchorOffset.x * scaleX, m_anchorOffset.y * scaleY);
        }
        else if (isTopBottomCenter)
        {
            // Top/Bottom center normalize X only
            return glm::vec2(m_anchorOffset.x * scaleX, m_anchorOffset.y);
        }
        else if (isLeftRightCenter)
        {
            // Left/Right center normalize Y only
            return glm::vec2(m_anchorOffset.x, m_anchorOffset.y * scaleY);
        }
        else
        {
            // Corner anchors no normalization (pixel offset)
            return m_anchorOffset;
        }
    }

    void UITransformComponent::SetAnchor(Anchor anchor, int windowWidth, int windowHeight)
    {
        m_anchor = anchor;
        m_anchorWindowWidth = windowWidth;
        m_anchorWindowHeight = windowHeight;
        
        // calculate offset from anchor point in pixels
        glm::vec2 anchorPoint = CalculateAnchorPoint(anchor, windowWidth, windowHeight);
        m_anchorOffset = m_position - anchorPoint;
    }

    void UITransformComponent::UpdatePositionFromAnchor(int windowWidth, int windowHeight)
    {
        if (windowWidth <= 0 || windowHeight <= 0)
        {
            return;
        }
        
        if (m_anchorWindowWidth <= 0 || m_anchorWindowHeight <= 0)
        {
            SetAnchor(m_anchor, windowWidth, windowHeight);
            return;
        }
        
        glm::vec2 newAnchorPoint = CalculateAnchorPoint(m_anchor, windowWidth, windowHeight);
        
        // determine if this is a center anchor = scales proportionally  .  or edge anchor maintains pixel distance
        bool isCenterAnchor = (m_anchor == Anchor::Center);
        bool isTopBottomCenter = (m_anchor == Anchor::TopCenter || m_anchor == Anchor::BottomCenter);
        bool isLeftRightCenter = (m_anchor == Anchor::LeftCenter || m_anchor == Anchor::RightCenter);
        
        glm::vec2 scaledOffset = m_anchorOffset;
        
        if (isCenterAnchor)
        {
            // center scale both X and Y proportionally
            float scaleX = static_cast<float>(windowWidth) / static_cast<float>(m_anchorWindowWidth);
            float scaleY = static_cast<float>(windowHeight) / static_cast<float>(m_anchorWindowHeight);
            scaledOffset = glm::vec2(m_anchorOffset.x * scaleX, m_anchorOffset.y * scaleY);
        }
        else if (isTopBottomCenter)
        {
            // Top/Bottom center scale X proportionally, maintain Y pixel distance
            float scaleX = static_cast<float>(windowWidth) / static_cast<float>(m_anchorWindowWidth);
            scaledOffset = glm::vec2(m_anchorOffset.x * scaleX, m_anchorOffset.y);
        }
        else if (isLeftRightCenter)
        {
            // Left/Right center maintain X pixel distance, scale Y proportionally
            float scaleY = static_cast<float>(windowHeight) / static_cast<float>(m_anchorWindowHeight);
            scaledOffset = glm::vec2(m_anchorOffset.x, m_anchorOffset.y * scaleY);
        }
        
        // Update position
        m_position = newAnchorPoint + scaledOffset;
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
        
        // te offset saved is normlized to REFERENCE_SIZE (except corner anchors which are pixels)
        // restore with reference size as the anchor window size
        m_anchor = anchor;
        m_anchorOffset = offset;
        m_anchorWindowWidth = REFERENCE_WIDTH;
        m_anchorWindowHeight = REFERENCE_HEIGHT;
        
        UpdatePositionFromAnchor(windowWidth, windowHeight);
    }
}
