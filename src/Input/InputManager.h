#pragma once

#include <SDL2/SDL.h>
#include <string>
#include <unordered_map>
#include <memory>

namespace ENGINE
{
    /**
     * @brief Input manager for handling keyboard and mouse input
     */
    class InputManager
    {
    public:
        struct MouseXY
        {
            int x;
            int y;
        };

        InputManager();

        /**
         * @brief Poll SDL events
         */
        void PollEvents();
        /**
         * @brief Process a single SDL event
         */
        void ProcessEvent(const SDL_Event& event);
        /**
         * @brief Reset per-frame input state
         */
        void ResetFrameState();
        /**
         * @brief Reset all input state
         */
        void ResetAllState();

        /**
         * @brief Check if mouse button is down
         */
        bool GetMouseDown(int button);
        /**
         * @brief Check if any mouse button is down
         */
        bool GetAnyMouseDown() const { return m_mouseDown; }
        /**
         * @brief Check if mouse is moving
         */
        bool GetMouseMove() const { return m_mouseMoving; }
        /**
         * @brief Get mouse motion delta
         */
        MouseXY GetMouseXY() const { return m_mouseMotion; }
        /**
         * @brief Get mouse position
         */
        MouseXY GetMousePos() const { return m_mousePosition; }

        /**
         * @brief Check if key is down
         */
        bool GetKeyDown(const std::string& key);
        /**
         * @brief Check if any key is down
         */
        bool GetAnyKeyDown() const { return m_keyDown; }

        /**
         * @brief Check if quit requested
         */
        bool GetQuit() const { return m_quit; }
        /**
         * @brief Set quit flag
         */
        void SetQuit(bool quit) { m_quit = quit; }

        /**
         * @brief Lock or unlock mouse cursor
         */
        void SetMouseLock(bool lock);
        /**
         * @brief Show or hide cursor
         */
        void ShowCursor(bool show);
        /**
         * @brief Check if cursor is visible
         */
        bool IsCursorVisible() const { return m_cursorVisible; }

    private:
        MouseXY m_mouseMotion;
        MouseXY m_mousePosition;
        bool m_mouseMoving;
        bool m_mouseIsLocked;
        bool m_cursorVisible;
        bool m_mouseDown;
        bool m_mouse1Down;
        bool m_mouse2Down;

        bool m_keyDown;
        std::unordered_map<std::string, bool> m_keyStates;

        bool m_quit;

        /**
         * @brief Update key state
         */
        void UpdateKeyState(SDL_Keycode key, bool pressed);
        /**
         * @brief Convert keycode to string
         */
        std::string KeycodeToString(SDL_Keycode key);
    };
}
