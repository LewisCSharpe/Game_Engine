#include "InputManager.h"
#include <iostream>

namespace ENGINE
{
    InputManager::InputManager()
        : m_mouseMoving(false),
        m_mouseIsLocked(false),
        m_mouseDown(false),
        m_mouse1Down(false),
        m_mouse2Down(false),
        m_keyDown(false),
        m_quit(false)
    {
        m_mouseMotion = { 0, 0 };
        m_mousePosition = { -1, -1 };
    }

    void InputManager::PollEvents()
    {
        // Reset per-frame states
        ResetFrameState();

        // Poll and process all SDL events
        SDL_Event event;
        while (SDL_PollEvent(&event))
        {
            ProcessEvent(event);
        }

        // Always update mouse position at the end (even if no motion event)
        // This ensures we have the current mouse position every frame
        if (!m_mouseIsLocked)
        {
            SDL_GetMouseState(&m_mousePosition.x, &m_mousePosition.y);
        }
    }

    void InputManager::ResetFrameState()
    {
        // Reset per-frame states (called at start of each frame)
        m_mouseMoving = false;
        m_mouseMotion = { 0, 0 };
        m_mouseDown = false;
        m_keyDown = false;
    }

    void InputManager::ResetAllState()
    {
        // Reset all input state (used when switching modes to prevent stale state)
        ResetFrameState();
        // Reset persistent mouse button states
        m_mouse1Down = false;
        m_mouse2Down = false;
        // Reset all key states
        m_keyStates.clear();
        // Reset mouse position
        m_mousePosition = { 0, 0 };
    }

    void InputManager::ProcessEvent(const SDL_Event& event)
    {
        switch (event.type)
        {
        case SDL_QUIT:
            m_quit = true;
            break;

        case SDL_MOUSEBUTTONDOWN:
            m_mouseDown = true;
            switch (event.button.button)
            {
            case SDL_BUTTON_LEFT:
                m_mouse1Down = true;
                break;
            case SDL_BUTTON_RIGHT:
                m_mouse2Down = true;
                break;
            }
            // Update mouse position on button press
            if (!m_mouseIsLocked)
            {
                SDL_GetMouseState(&m_mousePosition.x, &m_mousePosition.y);
            }
            break;

        case SDL_MOUSEBUTTONUP:
            switch (event.button.button)
            {
            case SDL_BUTTON_LEFT:
                m_mouse1Down = false;
                break;
            case SDL_BUTTON_RIGHT:
                m_mouse2Down = false;
                break;
            }
            // Update mouse position on button release
            if (!m_mouseIsLocked)
            {
                SDL_GetMouseState(&m_mousePosition.x, &m_mousePosition.y);
            }
            break;

        case SDL_MOUSEMOTION:
            m_mouseMoving = true;
            m_mouseMotion.x = event.motion.xrel;
            m_mouseMotion.y = event.motion.yrel;
            if (!m_mouseIsLocked)
            {
                SDL_GetMouseState(&m_mousePosition.x, &m_mousePosition.y);
            }
            break;

        case SDL_KEYDOWN:
            m_keyDown = true;
            UpdateKeyState(event.key.keysym.sym, true);
            // Handle ESCAPE key for window close
            if (event.key.keysym.sym == SDLK_ESCAPE)
            {
                m_quit = true;
            }
            break;

        case SDL_KEYUP:
            UpdateKeyState(event.key.keysym.sym, false);
            break;

        case SDL_WINDOWEVENT:
            // Handle window resize events (WindowSystem will query size directly)
            break;
        }
    }

    bool InputManager::GetMouseDown(int button)
    {
        if (button == 1) return m_mouse1Down;
        if (button == 2) return m_mouse2Down;
        return false;
    }

    bool InputManager::GetKeyDown(const std::string& key)
    {
        auto it = m_keyStates.find(key);
        if (it != m_keyStates.end())
        {
            return it->second;
        }
        return false;
    }

    void InputManager::SetMouseLock(bool lock)
    {
        m_mouseIsLocked = lock;
        SDL_SetRelativeMouseMode(lock ? SDL_TRUE : SDL_FALSE);
    }

    void InputManager::UpdateKeyState(SDL_Keycode key, bool pressed)
    {
        std::string keyStr = KeycodeToString(key);
        if (!keyStr.empty())
        {
            m_keyStates[keyStr] = pressed;
        }
    }

    std::string InputManager::KeycodeToString(SDL_Keycode key)
    {
        switch (key)
        {
        case SDLK_w: return "W";
        case SDLK_a: return "A";
        case SDLK_s: return "S";
        case SDLK_d: return "D";
        case SDLK_q: return "Q";
        case SDLK_e: return "E";
        case SDLK_SPACE: return "SPACE";
        case SDLK_ESCAPE: return "ESCAPE";
        case SDLK_UP: return "UP";
        case SDLK_DOWN: return "DOWN";
        case SDLK_LEFT: return "LEFT";
        case SDLK_RIGHT: return "RIGHT";
        case SDLK_b: return "B";
        default: return "";
        }
    }
}