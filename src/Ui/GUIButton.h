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

        /**
         * @brief Set button position
         */
        void SetPosition(const glm::vec2& position) { m_position = position; }
        /**
         * @brief Set button size
         */
        void SetSize(const glm::vec2& size) { m_size = size; }
        /**
         * @brief Get button position
         */
        glm::vec2 GetPosition() const { return m_position; }
        /**
         * @brief Get button size
         */
        glm::vec2 GetSize() const { return m_size; }

        /**
         * @brief Set button text
         */
        void SetText(const std::string& text) { m_text = text; }
        /**
         * @brief Get button text
         */
        const std::string& GetText() const { return m_text; }

        /**
         * @brief Set font size
         */
        void SetFontSize(unsigned int fontSize) { m_fontSize = fontSize; }
        /**
         * @brief Get font size
         */
        unsigned int GetFontSize() const { return m_fontSize; }

        /**
         * @brief Set click callback
         */
        void SetOnClick(std::function<void()> callback);
        
        /**
         * @brief Set release callback
         */
        void SetOnRelease(std::function<void()> callback);

        /**
         * @brief Set button color
         */
        void SetColor(const glm::vec4& color) { m_color = color; }
        /**
         * @brief Set hover color
         */
        void SetHoverColor(const glm::vec4& color) { m_hoverColor = color; }
        /**
         * @brief Set pressed color
         */
        void SetPressedColor(const glm::vec4& color) { m_pressedColor = color; }
        /**
         * @brief Get button color
         */
        glm::vec4 GetColor() const { return m_color; }
        /**
         * @brief Get hover color
         */
        glm::vec4 GetHoverColor() const { return m_hoverColor; }
        /**
         * @brief Get pressed color
         */
        glm::vec4 GetPressedColor() const { return m_pressedColor; }

        /**
         * @brief Update button state
         */
        void Update(InputManager* inputManager, int screenWidth, int screenHeight);

        /**
         * @brief Render button
         */
        void Render(std::shared_ptr<Shader> shader, int screenWidth, int screenHeight);

        /**
         * @brief Check if point is inside button bounds
         */
        bool IsPointInside(const glm::vec2& point) const;

        /**
         * @brief Check if button is hovered
         */
        bool IsHovered() const { return m_hovered; }
        /**
         * @brief Check if button is pressed
         */
        bool IsPressed() const { return m_pressed; }

    private:
        /**
         * @brief Create quad for rendering
         */
        void CreateQuad();

        glm::vec2 m_position;  // bottom left corner (screen-space)
        glm::vec2 m_size;    
        std::string m_text;
        unsigned int m_fontSize; 

        glm::vec4 m_color;      
        glm::vec4 m_hoverColor; 
        glm::vec4 m_pressedColor;

        std::function<void()> m_onClick;
        std::function<void()> m_onRelease;

        bool m_hovered;
        bool m_pressed;
        bool m_wasPressed;  
        bool m_wasMouseDown;  

        unsigned int m_vao;
        unsigned int m_vbo;
        unsigned int m_ebo; 
        bool m_quadInitialized;
        
        int m_buttonId;
    };
}
