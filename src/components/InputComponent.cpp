#include "InputComponent.h"
#include "InputManager.h"
#include <iostream>

namespace ENGINE
{
    InputComponent::InputComponent()
        : m_movementInput(0.0f), m_jumpPressed(false)
    {
    }

    void InputComponent::OnUpdate(float deltaTime)
    {
        if (!m_inputManager) return;

        // Reset input state
        m_movementInput = glm::vec3(0.0f);
        m_jumpPressed = false;

        // Read keyboard input
        if (IsKeyDown("W") || IsKeyDown("w"))
        {
            m_movementInput.z -= 1.0f; // Forward
        }
        if (IsKeyDown("S") || IsKeyDown("s"))
        {
            m_movementInput.z += 1.0f; // Backward
        }
        if (IsKeyDown("A") || IsKeyDown("a"))
        {
            m_movementInput.x -= 1.0f; // Left
        }
        if (IsKeyDown("D") || IsKeyDown("d"))
        {
            m_movementInput.x += 1.0f; // Right
        }
        if (IsKeyDown("SPACE"))
        {
            m_jumpPressed = true;
        }

        // Normalize diagonal movement
        if (glm::length(m_movementInput) > 0)
        {
            m_movementInput = glm::normalize(m_movementInput);
        }
    }

    bool InputComponent::IsKeyDown(const std::string& key) const
    {
        return m_inputManager ? m_inputManager->GetKeyDown(key) : false;
    }

    bool InputComponent::IsMouseDown(int button) const
    {
        return m_inputManager ? m_inputManager->GetMouseDown(button) : false;
    }

    glm::vec2 InputComponent::GetMousePosition() const
    {
        if (!m_inputManager) return glm::vec2(0.0f);
        auto mousePos = m_inputManager->GetMousePos();
        return glm::vec2(mousePos.x, mousePos.y);
    }

    glm::vec2 InputComponent::GetMouseMotion() const
    {
        if (!m_inputManager) return glm::vec2(0.0f);
        auto mouseMotion = m_inputManager->GetMouseXY();
        return glm::vec2(mouseMotion.x, mouseMotion.y);
    }

    void InputComponent::SetInputManager(std::shared_ptr<InputManager> inputManager)
    {
        m_inputManager = inputManager;
    }
}