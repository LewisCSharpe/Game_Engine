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

        void PollEvents();
        void ProcessEvent(const SDL_Event& event);  // Process a single event (used when events are polled elsewhere)
        void ResetFrameState();  // Reset per-frame states (call at start of each frame)
        void ResetAllState();    // Reset all input state (used when switching modes)

        // Mouse input
        bool GetMouseDown(int button);
        bool GetAnyMouseDown() const { return m_mouseDown; }
        bool GetMouseMove() const { return m_mouseMoving; }
        MouseXY GetMouseXY() const { return m_mouseMotion; }
        MouseXY GetMousePos() const { return m_mousePosition; }

        // Keyboard input
        bool GetKeyDown(const std::string& key);
        bool GetAnyKeyDown() const { return m_keyDown; }

        // Window events
        bool GetQuit() const { return m_quit; }
        void SetQuit(bool quit) { m_quit = quit; }

        void SetMouseLock(bool lock);
        void ShowCursor(bool show);
        bool IsCursorVisible() const { return m_cursorVisible; }

    private:
        // Mouse state
        MouseXY m_mouseMotion;
        MouseXY m_mousePosition;
        bool m_mouseMoving;
        bool m_mouseIsLocked;
        bool m_cursorVisible;
        bool m_mouseDown;
        bool m_mouse1Down;
        bool m_mouse2Down;

        // Keyboard state
        bool m_keyDown;
        std::unordered_map<std::string, bool> m_keyStates;

        // Window state
        bool m_quit;

        void UpdateKeyState(SDL_Keycode key, bool pressed);
        std::string KeycodeToString(SDL_Keycode key);
    };
}
