#pragma once

#include <SDL2/SDL.h>
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <string>
#include <memory>

namespace ENGINE
{
    /**
     * @brief Window system for managing SDL window and OpenGL context
     */
    class WindowSystem
    {
    public:
        WindowSystem(const std::string& title, int width, int height);
        ~WindowSystem();

        bool Initialize();
        void SwapBuffers();
        void Clear(float r = 0.0f, float g = 0.0f, float b = 0.0f, float a = 1.0f);

        void HandleEvents();
        bool ShouldClose() const { return m_shouldClose; }

        int GetWidth() const { return m_width; }
        int GetHeight() const { return m_height; }
        glm::vec2 GetSize() const { return glm::vec2(m_width, m_height); }

        float GetAspectRatio() const { return static_cast<float>(m_width) / static_cast<float>(m_height); }

        // Window management
        void SetVisible(bool visible);
        void SetTitle(const std::string& title);
        void SetShouldClose(bool shouldClose) { m_shouldClose = shouldClose; }

        // ImGui access
        SDL_Window* GetWindow() const { return m_window; }
        SDL_GLContext GetGLContext() const { return m_glContext; }

    private:
        SDL_Window* m_window = nullptr;
        SDL_GLContext m_glContext = nullptr;
        std::string m_title;
        int m_width = 0;
        int m_height = 0;
        bool m_shouldClose = false;

        bool InitializeSDL();
        bool InitializeGL();
    };
}
