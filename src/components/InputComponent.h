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

        /**
         * @brief Update input component
         */
        virtual void OnUpdate(float deltaTime) override;

        /**
         * @brief Check if key is currently pressed
         */
        bool IsKeyDown(const std::string& key) const;
        /**
         * @brief Check if mouse button is currently pressed
         */
        bool IsMouseDown(int button) const;
        /**
         * @brief Get current mouse position
         */
        glm::vec2 GetMousePosition() const;
        /**
         * @brief Get mouse motion delta
         */
        glm::vec2 GetMouseMotion() const;

        /**
         * @brief Get movement input vector
         */
        glm::vec3 GetMovementInput() const { return m_movementInput; }
        /**
         * @brief Check if jump was pressed
         */
        bool GetJumpPressed() const { return m_jumpPressed; }

        /**
         * @brief Set input manager instance
         */
        void SetInputManager(std::shared_ptr<InputManager> inputManager);

    private:
        std::shared_ptr<InputManager> m_inputManager;
        glm::vec3 m_movementInput;
        bool m_jumpPressed;
    };
}
