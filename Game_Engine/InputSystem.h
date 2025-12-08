#pragma once

#include "System.h"
#include <SDL2/SDL.h>
#include <unordered_map>
#include <string>
#include <glm/glm.hpp>

namespace ENGINE
{
    class InputSystem : public System
    {
    public:
        InputSystem();

        void Initialize() override;
        void Update(float deltaTime) override;
        void Shutdown() override;

        // Input query methods
        bool GetKeyDown(const std::string& key) const;
        bool GetKeyPressed(const std::string& key) const;
        bool GetKeyReleased(const std::string& key) const;

        bool GetMouseButtonDown(int button) const;
        glm::vec2 GetMousePosition() const;
        glm::vec2 GetMouseMotion() const;

        bool GetQuit() const { return m_quit; }

        // Mouse control
        void SetMouseLock(bool locked);

    private:
        void ProcessEvent(const SDL_Event& event);

    private:
        bool m_quit;
        glm::vec2 m_mousePosition;
        glm::vec2 m_mouseMotion;  // Fixed: Changed from m_motion to m_mouseMotion
        std::unordered_map<SDL_Keycode, bool> m_keyStates;
        std::unordered_map<SDL_Keycode, bool> m_keyPressed;
        std::unordered_map<SDL_Keycode, bool> m_keyReleased;
        bool m_mouseButtons[5];
        bool m_mouseLocked;
    };
}