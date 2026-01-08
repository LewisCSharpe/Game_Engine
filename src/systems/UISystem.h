#pragma once

#include "Core.h"
#include <GL/glew.h>
#include <memory>
#include <vector>
#include <glm/glm.hpp>

namespace ENGINE
{
    class GUIButton;
    class InputManager;
    class Shader;

    /**
     * @brief UI rendering system for GUI elements
     */
    class UISystem
    {
    public:
        UISystem();
        ~UISystem();

        /**
         * @brief Initialize UI system
         * @param core Core engine instance (for pause/exit functionality)
         */
        void Initialize(CoreWeakPtr core);

        /**
         * @brief Update UI elements (handle input)
         * @param inputManager Input manager for mouse/keyboard input
         * @param screenWidth Screen width
         * @param screenHeight Screen height
         */
        void Update(std::shared_ptr<InputManager> inputManager, int screenWidth, int screenHeight);

        /**
         * @brief Begin UI rendering (sets up state)
         */
        void BeginRender();

        /**
         * @brief Render UI elements
         * @param screenWidth Screen width
         * @param screenHeight Screen height
         */
        void Render(int screenWidth, int screenHeight);

        /**
         * @brief End UI rendering (restores state)
         */
        void EndRender();

        /**
         * @brief Add a button to the UI system
         */
        void AddButton(std::shared_ptr<GUIButton> button);

        /**
         * @brief Cleanup resources
         */
        void Cleanup();

    private:
        void CreateDefaultButtons();

        bool m_initialized;
        std::shared_ptr<Shader> m_guiShader;
        std::vector<std::shared_ptr<GUIButton>> m_buttons;
        CoreWeakPtr m_core;  // Use weak_ptr to break circular reference with Core
    };
}
