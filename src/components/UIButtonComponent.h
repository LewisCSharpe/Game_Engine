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

        // Font size (0 = use default from UISystem)
        void SetFontSize(unsigned int fontSize);
        unsigned int GetFontSize() const;

        // Click callback
        void SetOnClick(std::function<void()> callback);

        // Colors
        void SetColor(const glm::vec4& color);
        void SetHoverColor(const glm::vec4& color);
        void SetPressedColor(const glm::vec4& color);

        // Get current visual state
        bool IsHovered() const;
        bool IsPressed() const;

        // Get internal GUIButton (for rendering)
        std::shared_ptr<GUIButton> GetGUIButton() const { return m_button; }

        // Sync transform from UITransformComponent to button (public for UISystem)
        void SyncTransformToButton();

    private:

        std::shared_ptr<GUIButton> m_button;
    };
}
