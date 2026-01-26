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
        /**
         * @brief Construct window system
         */
        WindowSystem(const std::string& title, int width, int height);
        ~WindowSystem();

        /**
         * @brief Initialize window and OpenGL context
         */
        bool Initialize();
        /**
         * @brief Swap front and back buffers
         */
        void SwapBuffers();
        /**
         * @brief Clear screen
         */
        void Clear(float r = 0.0f, float g = 0.0f, float b = 0.0f, float a = 1.0f);

        /**
         * @brief Handle window events
         */
        void HandleEvents();
        /**
         * @brief Check if window should close
         */
        bool ShouldClose() const { return m_shouldClose; }

        /**
         * @brief Get window width
         */
        int GetWidth() const { return m_width; }
        /**
         * @brief Get window height
         */
        int GetHeight() const { return m_height; }
        /**
         * @brief Get window size
         */
        glm::vec2 GetSize() const { return glm::vec2(m_width, m_height); }

        /**
         * @brief Get aspect ratio
         */
        float GetAspectRatio() const { return static_cast<float>(m_width) / static_cast<float>(m_height); }

        /**
         * @brief Set window visibility
         */
        void SetVisible(bool visible);
        /**
         * @brief Set window title
         */
        void SetTitle(const std::string& title);
        /**
         * @brief Set should close flag
         */
        void SetShouldClose(bool shouldClose) { m_shouldClose = shouldClose; }

        /**
         * @brief Get SDL window pointer
         */
        SDL_Window* GetWindow() const { return m_window; }
        /**
         * @brief Get OpenGL context
         */
        SDL_GLContext GetGLContext() const { return m_glContext; }

    private:
        SDL_Window* m_window = nullptr;
        SDL_GLContext m_glContext = nullptr;
        std::string m_title;
        int m_width = 0;
        int m_height = 0;
        bool m_shouldClose = false;

        /**
         * @brief Initialize SDL
         */
        bool InitializeSDL();
        /**
         * @brief Initialize OpenGL
         */
        bool InitializeGL();
    };
}
