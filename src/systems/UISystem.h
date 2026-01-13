#pragma once

#include "Core.h"
#include <GL/glew.h>
#include <memory>
#include <vector>
#include <unordered_map>
#include <glm/glm.hpp>

namespace ENGINE
{
    class GUIButton;
    class InputManager;
    class Shader;
    class TextRenderer;
    class Font;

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
         * @brief Clear all buttons (used when switching contexts)
         */
        void ClearButtons();

        /**
         * @brief Set the font size for text rendering
         * @param fontSize New font size in pixels
         * @return true if font was reloaded successfully, false otherwise
         */
        bool SetFontSize(unsigned int fontSize);

        /**
         * @brief Get the current font size
         */
        unsigned int GetFontSize() const { return m_fontSize; }

        /**
         * @brief Check if UI system is initialized
         */
        bool IsInitialized() const { return m_initialized; }

        /**
         * @brief Cleanup resources
         */
        void Cleanup();

    private:
        bool m_initialized;
        std::shared_ptr<Shader> m_guiShader;
        std::vector<std::shared_ptr<GUIButton>> m_buttons;
        CoreWeakPtr m_core;  // Use weak_ptr to break circular reference with Core
        
        // Text rendering
        std::shared_ptr<TextRenderer> m_textRenderer;
        std::shared_ptr<Font> m_defaultFont;
        std::string m_fontPath;
        unsigned int m_fontSize;
        // Font cache is managed by ResourceManager
        
        // Helper method to get or create a font at a specific size
        std::shared_ptr<Font> GetOrCreateFont(unsigned int fontSize);
    };
}
