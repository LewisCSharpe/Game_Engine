#pragma once

#include <SDL2/SDL.h>
#include <GL/glew.h>
#include <string>
#include <memory>
#include <glm/glm.hpp>
#include <glm/ext.hpp>

namespace ENGINE
{
    class Window
    {
    public:
        Window(const std::string& title, int width, int height);
        ~Window();

        bool Initialize();
        void SwapBuffers();
        void Clear(float r = 0.0f, float g = 0.0f, float b = 0.0f, float a = 1.0f);

        glm::vec2 GetSize() const { return glm::vec2(m_width, m_height); }
        bool ShouldClose() const { return m_shouldClose; }

        SDL_Window* GetSDLWindow() const { return m_window; }

    private:
        SDL_Window* m_window;
        SDL_GLContext m_glContext;
        std::string m_title;
        int m_width;
        int m_height;
        bool m_shouldClose;
    };
}
