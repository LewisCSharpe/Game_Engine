#pragma once

#include <string>
#include <functional>
#include <memory>
#include <glm/glm.hpp>

namespace ENGINE
{
    class InputManager;
    class Shader;

    /**
     * @brief GUI Button component for interactive UI elements
     */
    class GUIButton
    {
    public:
        GUIButton();
        ~GUIButton();

        // Position and size (screen-space coordinates, bottom-left origin)
        void SetPosition(const glm::vec2& position) { m_position = position; }
        void SetSize(const glm::vec2& size) { m_size = size; }
        glm::vec2 GetPosition() const { return m_position; }
        glm::vec2 GetSize() const { return m_size; }

        // Text label
        void SetText(const std::string& text) { m_text = text; }
        const std::string& GetText() const { return m_text; }

        // Font size (0 = use default from UISystem)
        void SetFontSize(unsigned int fontSize) { m_fontSize = fontSize; }
        unsigned int GetFontSize() const { return m_fontSize; }

        // Click callback
        void SetOnClick(std::function<void()> callback);
        
        // Release callback
        void SetOnRelease(std::function<void()> callback);

        // Colors
        void SetColor(const glm::vec4& color) { m_color = color; }
        void SetHoverColor(const glm::vec4& color) { m_hoverColor = color; }
        void SetPressedColor(const glm::vec4& color) { m_pressedColor = color; }
        glm::vec4 GetColor() const { return m_color; }
        glm::vec4 GetHoverColor() const { return m_hoverColor; }
        glm::vec4 GetPressedColor() const { return m_pressedColor; }

        // Update button state (call each frame)
        void Update(InputManager* inputManager, int screenWidth, int screenHeight);

        // Render button (call during UI rendering)
        void Render(std::shared_ptr<Shader> shader, int screenWidth, int screenHeight);

        // Check if point is inside button bounds
        bool IsPointInside(const glm::vec2& point) const;

        // Get current visual state
        bool IsHovered() const { return m_hovered; }
        bool IsPressed() const { return m_pressed; }

    private:
        void CreateQuad();

        glm::vec2 m_position;  // Bottom-left corner (screen-space)
        glm::vec2 m_size;       // Width and height
        std::string m_text;
        unsigned int m_fontSize; // Font size (0 = use default)

        glm::vec4 m_color;       // Normal color (RGBA)
        glm::vec4 m_hoverColor; // Hover color
        glm::vec4 m_pressedColor; // Pressed color

        std::function<void()> m_onClick;
        std::function<void()> m_onRelease;

        // State
        bool m_hovered;
        bool m_pressed;
        bool m_wasPressed;  // Track previous frame pressed state for click detection
        bool m_wasMouseDown;  // Track previous frame mouse button state

        // Rendering
        unsigned int m_vao;
        unsigned int m_vbo;
        unsigned int m_ebo;  // Element buffer object
        bool m_quadInitialized;
        
        // Debug: Unique ID for each button instance
        int m_buttonId;
    };
}
