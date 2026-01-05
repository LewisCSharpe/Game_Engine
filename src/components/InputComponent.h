#pragma once

#include "Component.h"
#include "InputManager.h"
#include <glm/glm.hpp>
#include <memory>

// Forward declaration
class InputManager;

namespace ENGINE
{
    /**
     * @brief Input component for handling user input
     */
    class InputComponent : public Component
    {
    public:
        InputComponent();

        virtual void OnUpdate(float deltaTime) override;

        // Input state getters
        bool IsKeyDown(const std::string& key) const;
        bool IsMouseDown(int button) const;
        glm::vec2 GetMousePosition() const;
        glm::vec2 GetMouseMotion() const;

        // Movement getters
        glm::vec3 GetMovementInput() const { return m_movementInput; }
        bool GetJumpPressed() const { return m_jumpPressed; }

        void SetInputManager(std::shared_ptr<InputManager> inputManager);

    private:
        std::shared_ptr<InputManager> m_inputManager;
        glm::vec3 m_movementInput;
        bool m_jumpPressed;
    };
}
