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
        , m_fontSize(0)
        , m_color(1.0f, 1.0f, 1.0f, 1.0f)
        , m_hoverColor(0.7f, 0.7f, 0.7f, 1.0f)
        , m_pressedColor(0.2f, 0.2f, 0.2f, 1.0f)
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

        // Create quad vertices 
        float vertices[] = {
            0.0f, 0.0f, 0.0f, 0.0f,
            1.0f, 0.0f, 1.0f, 0.0f,
            1.0f, 1.0f, 1.0f, 1.0f,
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

        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);

        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
        glEnableVertexAttribArray(1);

        glBindVertexArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, 0);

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

        auto mousePos = inputManager->GetMousePos();
        
        // Validate mouse pos (SDL returns -1, -1 if mouse is outside window)
        if (mousePos.x < 0 || mousePos.y < 0 || mousePos.x >= screenWidth || mousePos.y >= screenHeight)
        {
            m_hovered = false;
            m_pressed = false;
            m_wasPressed = false;
            // mouse down not reset as should be tracked outside window
            return;
        }

        // convert from SDL coordinates (top left) to screen space (bottom left)
        glm::vec2 screenPos(mousePos.x, screenHeight - mousePos.y - 1);

        // hoverd
        m_hovered = IsPointInside(screenPos);

        // pressed
        bool mouseDown = inputManager->GetMouseDown(1);
        m_pressed = m_hovered && mouseDown;

        // click
        bool mouseJustPressed = mouseDown && !m_wasMouseDown;
        
        if (m_hovered && mouseJustPressed)
        {
            m_wasMouseDown = mouseDown; // reset state to prevents duplicate clicks 
            
            // click callback if it's set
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

        bool mouseJustReleased = !mouseDown && m_wasMouseDown && m_wasPressed;
        
        if (m_hovered && mouseJustReleased)
        {
            // release callback if it's set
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

        glm::vec4 currentColor = m_color;
        if (m_pressed)
        {
            currentColor = m_pressedColor;
        }
        else if (m_hovered)
        {
            currentColor = m_hoverColor;
        }

        // Create quad with screen space coords
        float x1 = m_position.x;
        float y1 = m_position.y;
        float x2 = m_position.x + m_size.x;
        float y2 = m_position.y + m_size.y;

        float vertices[] = {
            x1, y1, 0.0f, 0.0f,  // bottom left
            x2, y1, 1.0f, 0.0f,  // bottom right
            x2, y2, 1.0f, 1.0f,  // top right
            x1, y2, 0.0f, 1.0f   // top left
        };

        glBindVertexArray(m_vao);
        glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_DYNAMIC_DRAW);
        glBindBuffer(GL_ARRAY_BUFFER, 0);

        shader->Use();
        shader->SetUniform("uScreenSize", glm::vec2(screenWidth, screenHeight));
        shader->SetUniform("uColor", currentColor);
        shader->SetUniform("uUseTexture", false);

        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
        glBindVertexArray(0);
    }
}
