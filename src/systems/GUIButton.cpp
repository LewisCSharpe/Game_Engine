#include "GUIButton.h"
#include "InputManager.h"
#include "Shader.h"
#include <GL/glew.h>
#include <iostream>

namespace ENGINE
{
    GUIButton::GUIButton()
        : m_position(0.0f, 0.0f)
        , m_size(100.0f, 40.0f)
        , m_text("Button")
        , m_fontSize(0)  // 0 = use default from UISystem
        , m_color(0.3f, 0.3f, 0.7f, 1.0f)
        , m_hoverColor(0.4f, 0.4f, 0.8f, 1.0f)
        , m_pressedColor(0.2f, 0.2f, 0.6f, 1.0f)
        , m_hovered(false)
        , m_pressed(false)
        , m_wasPressed(false)
        , m_wasMouseDown(false)
        , m_vao(0)
        , m_vbo(0)
        , m_ebo(0)
        , m_quadInitialized(false)
    {
        static int buttonIdCounter = 0;
        m_buttonId = ++buttonIdCounter;
    }

    GUIButton::~GUIButton()
    {
        if (m_ebo != 0)
        {
            glDeleteBuffers(1, &m_ebo);
        }
        if (m_vbo != 0)
        {
            glDeleteBuffers(1, &m_vbo);
        }
        if (m_vao != 0)
        {
            glDeleteVertexArrays(1, &m_vao);
        }
    }

    void GUIButton::CreateQuad()
    {
        if (m_quadInitialized) return;

        // Create quad vertices (2 triangles forming a rectangle)
        // Position (x, y) and texture coordinates (u, v)
        // We'll update positions dynamically in Render(), so use placeholder values
        float vertices[] = {
            // Bottom-left
            0.0f, 0.0f, 0.0f, 0.0f,
            // Bottom-right
            1.0f, 0.0f, 1.0f, 0.0f,
            // Top-right
            1.0f, 1.0f, 1.0f, 1.0f,
            // Top-left
            0.0f, 1.0f, 0.0f, 1.0f
        };

        unsigned int indices[] = {
            0, 1, 2,
            2, 3, 0
        };

        glGenVertexArrays(1, &m_vao);
        glGenBuffers(1, &m_vbo);
        glGenBuffers(1, &m_ebo);

        glBindVertexArray(m_vao);

        glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_DYNAMIC_DRAW);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

        // Position attribute (location 0)
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);

        // Texture coordinate attribute (location 1)
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
        glEnableVertexAttribArray(1);

        glBindVertexArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        // EBO is stored in VAO state, but we keep the ID for cleanup

        m_quadInitialized = true;
    }

    void GUIButton::SetOnClick(std::function<void()> callback)
    {
        m_onClick = callback;
    }

    void GUIButton::SetOnRelease(std::function<void()> callback)
    {
        m_onRelease = callback;
    }

    bool GUIButton::IsPointInside(const glm::vec2& point) const
    {
        return point.x >= m_position.x &&
               point.x <= m_position.x + m_size.x &&
               point.y >= m_position.y &&
               point.y <= m_position.y + m_size.y;
    }

    void GUIButton::Update(InputManager* inputManager, int screenWidth, int screenHeight)
    {
        if (!inputManager)
        {
            m_hovered = false;
            m_pressed = false;
            m_wasPressed = false;
            m_wasMouseDown = false;
            return;
        }

        // Get mouse position (SDL uses top-left origin, convert to bottom-left)
        auto mousePos = inputManager->GetMousePos();
        
        // Validate mouse position (SDL returns -1, -1 if mouse is outside window)
        if (mousePos.x < 0 || mousePos.y < 0 || 
            mousePos.x >= screenWidth || mousePos.y >= screenHeight)
        {
            m_hovered = false;
            m_pressed = false;
            m_wasPressed = false;
            // Don't reset m_wasMouseDown here - we want to track mouse state even when outside
            return;
        }

        // Convert from SDL coordinates (top-left origin) to screen-space (bottom-left origin)
        // SDL: (0,0) = top-left, Y increases downward
        // Screen-space: (0,0) = bottom-left, Y increases upward
        glm::vec2 screenPos(mousePos.x, screenHeight - mousePos.y - 1);

        // Check if mouse is over button
        m_hovered = IsPointInside(screenPos);

        // Check if mouse button is pressed
        bool mouseDown = inputManager->GetMouseDown(1);
        m_pressed = m_hovered && mouseDown;

        // Detect click: mouse button was just pressed down this frame AND mouse is over button
        // We detect the transition from mouse button up to mouse button down while hovering
        bool mouseJustPressed = mouseDown && !m_wasMouseDown;
        
        if (m_hovered && mouseJustPressed)
        {
            // IMPORTANT: Update m_wasMouseDown immediately after detecting the click
            // This prevents duplicate clicks when Update() is called multiple times per frame
            // If Update() is called again in the same frame, m_wasMouseDown will already be true,
            // so mouseJustPressed will be false and the click won't fire again
            m_wasMouseDown = mouseDown;
            
            // Call the click callback if it's set
            if (static_cast<bool>(m_onClick))
            {
                try
                {
                    m_onClick();
                }
                catch (const std::exception& e)
                {
                    std::cerr << "GUIButton[" << m_text << "]: Error in click callback: " << e.what() << std::endl;
                }
            }
        }

        // Detect release: mouse button was just released this frame AND mouse is over button
        // We detect the transition from mouse button down to mouse button up while hovering
        bool mouseJustReleased = !mouseDown && m_wasMouseDown && m_wasPressed;
        
        if (m_hovered && mouseJustReleased)
        {
            // Call the release callback if it's set
            if (static_cast<bool>(m_onRelease))
            {
                try
                {
                    m_onRelease();
                }
                catch (const std::exception& e)
                {
                    std::cerr << "GUIButton[" << m_text << "]: Error in release callback: " << e.what() << std::endl;
                }
            }
        }

        // Update state for next frame
        m_wasPressed = m_pressed;
        m_wasMouseDown = mouseDown;
    }

    void GUIButton::Render(std::shared_ptr<Shader> shader, int screenWidth, int screenHeight)
    {
        if (!shader)
        {
            return;
        }

        if (!m_quadInitialized)
        {
            CreateQuad();
            if (!m_quadInitialized) return;
        }

        // Determine color based on state
        glm::vec4 currentColor = m_color;
        if (m_pressed)
        {
            currentColor = m_pressedColor;
        }
        else if (m_hovered)
        {
            currentColor = m_hoverColor;
        }

        // Create quad with actual screen coordinates (screen-space, bottom-left origin)
        float x1 = m_position.x;
        float y1 = m_position.y;
        float x2 = m_position.x + m_size.x;
        float y2 = m_position.y + m_size.y;

        float vertices[] = {
            x1, y1, 0.0f, 0.0f,  // Bottom-left
            x2, y1, 1.0f, 0.0f,  // Bottom-right
            x2, y2, 1.0f, 1.0f,  // Top-right
            x1, y2, 0.0f, 1.0f   // Top-left
        };

        // Update vertex buffer with screen coordinates
        glBindVertexArray(m_vao);
        glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_DYNAMIC_DRAW);
        glBindBuffer(GL_ARRAY_BUFFER, 0);

        // Set shader uniforms
        shader->Use();
        shader->SetUniform("uScreenSize", glm::vec2(screenWidth, screenHeight));
        shader->SetUniform("uColor", currentColor);
        shader->SetUniform("uUseTexture", false);

        // Render using element buffer (indices are stored in VAO)
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
        glBindVertexArray(0);
    }
}
