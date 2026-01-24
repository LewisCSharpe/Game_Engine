#pragma once

#include "Component.h"
#include "UITransformComponent.h"
#include "GUIButton.h"
#include <string>
#include <functional>
#include <memory>
#include <glm/glm.hpp>

namespace ENGINE
{
    class InputManager;
    class Shader;
    class UIObject;
    class Font;
    class Script;

    /**
     * @brief Button component for UIObjects
     * Wraps GUIButton functionality and uses UITransformComponent for positioning
     */
    class UIButtonComponent : public Component
    {
    public:
        UIButtonComponent();
        virtual ~UIButtonComponent();

        // Lifecycle
        virtual void OnStart() override;
        virtual void OnUpdate(float deltaTime) override;
        virtual void OnDraw() override;
        virtual void OnDestroy() override;

        // Text label
        void SetText(const std::string& text);
        const std::string& GetText() const;

        // Font size (0 = use default from UISystem, but GetFontSize returns actual size)
        void SetFontSize(unsigned int fontSize);
        unsigned int GetFontSize() const;  // Returns actual font size (default if 0)
        unsigned int GetStoredFontSize() const;  // Returns stored value (0 if using default)

        // Font path
        void SetFontPath(const std::string& fontPath);
        const std::string& GetFontPath() const;

        // Click callback
        void SetOnClick(std::function<void()> callback);
        
        // Release callback
        void SetOnRelease(std::function<void()> callback);

        // Colors
        void SetColor(const glm::vec4& color);
        void SetHoverColor(const glm::vec4& color);
        void SetPressedColor(const glm::vec4& color);
        glm::vec4 GetColor() const;
        glm::vec4 GetHoverColor() const;
        glm::vec4 GetPressedColor() const;

        // Text color
        void SetTextColor(const glm::vec4& color);
        glm::vec4 GetTextColor() const;

        // Get current visual state
        bool IsHovered() const;
        bool IsPressed() const;

        // Get internal GUIButton (for rendering)
        std::shared_ptr<GUIButton> GetGUIButton() const { return m_button; }

        // Sync transform from UITransformComponent to button (public for UISystem)
        void SyncTransformToButton();

        // Get cached font (for UISystem rendering)
        std::shared_ptr<Font> GetCachedFont() const { return m_cachedFont; }
        float GetRenderScale() const { return m_renderScale; }

        // Script management
        const std::string& GetScriptTypeName() const { return m_scriptTypeName; }
        void SetScriptTypeName(const std::string& scriptTypeName);
        
        // Clear script instance without calling OnDestroy (for DLL unloading)
        void ClearScriptInstance() { m_scriptInstance.reset(); }

    private:
        void UpdateCachedFont();  // Update font cache when fontSize changes
        void UpdateScriptInstance();  // Create or update script instance when script type name changes

        std::shared_ptr<GUIButton> m_button;
        std::shared_ptr<Font> m_cachedFont;  // Cached font for this component
        unsigned int m_cachedFontSize;  // Track font size to detect changes
        std::string m_fontPath;  // Font file path (relative to assets/fonts)
        std::string m_cachedFontPath;  // Track font path to detect changes
        float m_renderScale;  // Render scale for this font
        glm::vec4 m_textColor;  // Text color (RGBA)
        
        // Script support
        std::string m_scriptTypeName;
        std::shared_ptr<Script> m_scriptInstance;
    };
}
