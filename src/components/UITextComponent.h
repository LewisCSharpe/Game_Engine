#pragma once

#include "Component.h"
#include "UITransformComponent.h"
#include <string>
#include <memory>
#include <glm/glm.hpp>

namespace ENGINE
{
    class UIObject;
    class Font;

    /**
     * @brief Text component for UIObjects
     * Displays text without button functionality
     * Editable through editor and ready for scripting support
     */
    class UITextComponent : public Component
    {
    public:
        UITextComponent();
        virtual ~UITextComponent();

        // Lifecycle
        virtual void OnStart() override;
        virtual void OnUpdate(float deltaTime) override;
        virtual void OnDraw() override;
        virtual void OnDestroy() override;

        // Text content
        void SetText(const std::string& text);
        const std::string& GetText() const;

        // Font size (0 = use default from UISystem, but GetFontSize returns actual size)
        void SetFontSize(unsigned int fontSize);
        unsigned int GetFontSize() const;  // Returns actual font size (default if 0)
        unsigned int GetStoredFontSize() const;  // Returns stored value (0 if using default)

        // Font path
        void SetFontPath(const std::string& fontPath);
        const std::string& GetFontPath() const;

        // Color (RGBA)
        void SetColor(const glm::vec4& color);
        glm::vec4 GetColor() const;

        // Sync transform from UITransformComponent (public for UISystem)
        void SyncTransform();

        // Get cached font (for UISystem rendering)
        std::shared_ptr<Font> GetCachedFont() const { return m_cachedFont; }
        float GetRenderScale() const { return m_renderScale; }

    private:
        void UpdateCachedFont();  // Update font cache when fontSize changes

        std::string m_text;
        unsigned int m_fontSize;
        std::string m_fontPath;  // Font file path (relative to assets/fonts)
        glm::vec4 m_color;
        glm::vec2 m_position;
        glm::vec2 m_size;
        std::shared_ptr<Font> m_cachedFont;  // Cached font for this component
        unsigned int m_cachedFontSize;  // Track font size to detect changes
        std::string m_cachedFontPath;  // Track font path to detect changes
        float m_renderScale;  // Render scale for this font
    };
}
