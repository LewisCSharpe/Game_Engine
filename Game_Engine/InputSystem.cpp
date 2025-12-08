#include "InputSystem.h"
#include <iostream>

namespace ENGINE
{
    InputSystem::InputSystem()
        : m_quit(false)
        , m_mousePosition(0.0f)
        , m_mouseMotion(0.0f)  // Fixed: Changed from m_motion to m_mouseMotion
        , m_mouseLocked(false)
    {
        // Initialize mouse buttons
        for (int i = 0; i < 5; i++)
        {
            m_mouseButtons[i] = false;
        }
    }

    void InputSystem::Initialize()
    {
        System::Initialize();
        std::cout << "InputSystem Initialized" << std::endl;
    }

    void InputSystem::Update(float deltaTime)
    {
        SDL_Event event;
        m_mouseMotion = glm::vec2(0.0f);  // Fixed: Changed from m_motion to m_mouseMotion

        // Clear pressed/released states
        m_keyPressed.clear();
        m_keyReleased.clear();

        while (SDL_PollEvent(&event))
        {
            ProcessEvent(event);
        }

        // Update mouse position
        int mouseX, mouseY;
        SDL_GetMouseState(&mouseX, &mouseY);
        m_mousePosition = glm::vec2(mouseX, mouseY);
    }

    void InputSystem::ProcessEvent(const SDL_Event& event)
    {
        switch (event.type)
        {
        case SDL_QUIT:
            m_quit = true;
            break;

        case SDL_KEYDOWN:
            m_keyStates[event.key.keysym.sym] = true;
            m_keyPressed[event.key.keysym.sym] = true;
            break;

        case SDL_KEYUP:
            m_keyStates[event.key.keysym.sym] = false;
            m_keyReleased[event.key.keysym.sym] = true;
            break;

        case SDL_MOUSEBUTTONDOWN:
            if (event.button.button >= 1 && event.button.button <= 5)
            {
                m_mouseButtons[event.button.button - 1] = true;
            }
            break;

        case SDL_MOUSEBUTTONUP:
            if (event.button.button >= 1 && event.button.button <= 5)
            {
                m_mouseButtons[event.button.button - 1] = false;
            }
            break;

        case SDL_MOUSEMOTION:
            m_mouseMotion.x += event.motion.xrel;  // Fixed: Changed from m_motion to m_mouseMotion
            m_mouseMotion.y += event.motion.yrel;  // Fixed: Changed from m_motion to m_mouseMotion
            break;
        }
    }

    void InputSystem::Shutdown()
    {
        System::Shutdown();
        std::cout << "InputSystem Shutdown" << std::endl;
    }

    bool InputSystem::GetKeyDown(const std::string& key) const
    {
        // Convert string to SDL_Keycode (simplified)
        SDL_Keycode code = SDLK_UNKNOWN;
        if (key == "w" || key == "W") code = SDLK_w;
        else if (key == "a" || key == "A") code = SDLK_a;
        else if (key == "s" || key == "S") code = SDLK_s;
        else if (key == "d" || key == "D") code = SDLK_d;
        else if (key == "space") code = SDLK_SPACE;
        else if (key == "escape") code = SDLK_ESCAPE;

        auto it = m_keyStates.find(code);
        return it != m_keyStates.end() && it->second;
    }

    bool InputSystem::GetKeyPressed(const std::string& key) const
    {
        SDL_Keycode code = SDLK_UNKNOWN;
        if (key == "w" || key == "W") code = SDLK_w;
        else if (key == "a" || key == "A") code = SDLK_a;
        else if (key == "s" || key == "S") code = SDLK_s;
        else if (key == "d" || key == "D") code = SDLK_d;
        else if (key == "space") code = SDLK_SPACE;

        auto it = m_keyPressed.find(code);
        return it != m_keyPressed.end() && it->second;
    }

    bool InputSystem::GetKeyReleased(const std::string& key) const
    {
        SDL_Keycode code = SDLK_UNKNOWN;
        if (key == "w" || key == "W") code = SDLK_w;
        else if (key == "a" || key == "A") code = SDLK_a;
        else if (key == "s" || key == "S") code = SDLK_s;
        else if (key == "d" || key == "D") code = SDLK_d;
        else if (key == "space") code = SDLK_SPACE;

        auto it = m_keyReleased.find(code);
        return it != m_keyReleased.end() && it->second;
    }

    bool InputSystem::GetMouseButtonDown(int button) const
    {
        if (button >= 1 && button <= 5)
        {
            return m_mouseButtons[button - 1];
        }
        return false;
    }

    glm::vec2 InputSystem::GetMousePosition() const
    {
        return m_mousePosition;
    }

    glm::vec2 InputSystem::GetMouseMotion() const
    {
        return m_mouseMotion;  // Fixed: Changed from m_motion to m_mouseMotion
    }

    void InputSystem::SetMouseLock(bool locked)
    {
        m_mouseLocked = locked;
        SDL_SetRelativeMouseMode(locked ? SDL_TRUE : SDL_FALSE);
    }
}