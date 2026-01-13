#include "WindowSystem.h"
#include <iostream>

namespace ENGINE
{
    WindowSystem::WindowSystem(const std::string& title, int width, int height)
        : m_title(title), m_width(width), m_height(height)
    {
    }

    WindowSystem::~WindowSystem()
    {
        if (m_glContext)
        {
            SDL_GL_DeleteContext(m_glContext);
            m_glContext = nullptr;
        }
        if (m_window)
        {
            SDL_DestroyWindow(m_window);
            m_window = nullptr;
        }
        // Note: SDL_Quit() should only be called once when the application exits,
        // not when individual windows are destroyed. It's handled in Core::Stop() or main().
        std::cout << "WindowSystem destroyed" << std::endl;
    }

    bool WindowSystem::Initialize()
    {
        if (!InitializeSDL())
        {
            std::cerr << "Failed to initialize SDL" << std::endl;
            return false;
        }

        if (!InitializeGL())
        {
            std::cerr << "Failed to initialize OpenGL" << std::endl;
            return false;
        }

        std::cout << "WindowSystem initialized successfully" << std::endl;
        return true;
    }

    bool WindowSystem::InitializeSDL()
    {
        if (SDL_Init(SDL_INIT_VIDEO) < 0)
        {
            std::cerr << "SDL could not initialize! SDL_Error: " << SDL_GetError() << std::endl;
            return false;
        }

        // Set OpenGL attributes
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
        SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
        SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
        SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);

        // Create window
        m_window = SDL_CreateWindow(
            m_title.c_str(),
            SDL_WINDOWPOS_CENTERED,
            SDL_WINDOWPOS_CENTERED,
            m_width,
            m_height,
            SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE
        );

        if (!m_window)
        {
            std::cerr << "Window could not be created! SDL_Error: " << SDL_GetError() << std::endl;
            return false;
        }

        return true;
    }

    bool WindowSystem::InitializeGL()
    {
        m_glContext = SDL_GL_CreateContext(m_window);
        if (!m_glContext)
        {
            std::cerr << "OpenGL context could not be created! SDL_Error: " << SDL_GetError() << std::endl;
            return false;
        }

        // Initialize GLEW
        glewExperimental = GL_TRUE;
        GLenum glewError = glewInit();
        if (glewError != GLEW_OK)
        {
            std::cerr << "Error initializing GLEW: " << glewGetErrorString(glewError) << std::endl;
            return false;
        }

        // Immediate updates
        SDL_GL_SetSwapInterval(0);

        // Enable depth testing
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LESS);

        // Enable blending for transparency
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        // Enable face culling
        glEnable(GL_CULL_FACE);
        glCullFace(GL_BACK);
        glFrontFace(GL_CCW);

        // Set viewport
        glViewport(0, 0, m_width, m_height);

        // Set clear color
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);

        std::cout << "OpenGL initialized successfully" << std::endl;
        std::cout << "OpenGL Version: " << glGetString(GL_VERSION) << std::endl;
        std::cout << "GLSL Version: " << glGetString(GL_SHADING_LANGUAGE_VERSION) << std::endl;

        return true;
    }

    void WindowSystem::SwapBuffers()
    {
        SDL_GL_SwapWindow(m_window);
    }

    void WindowSystem::Clear(float r, float g, float b, float a)
    {
        glClearColor(r, g, b, a);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    }

    void WindowSystem::HandleEvents()
    {
        // NOTE: InputManager now polls events first, so we need to check window state
        // by querying SDL directly rather than polling events (which would consume them)
        
        // Check for window resize by querying current window size
        int currentWidth, currentHeight;
        SDL_GetWindowSize(m_window, &currentWidth, &currentHeight);
        
        if (currentWidth != m_width || currentHeight != m_height)
        {
            m_width = currentWidth;
            m_height = currentHeight;
            glViewport(0, 0, m_width, m_height);
            std::cout << "Window resized to: " << m_width << "x" << m_height << std::endl;
        }
        
        // Check if window should close (InputManager handles SDL_QUIT and sets m_quit)
        // We can check this via InputManager if needed, but for now we'll rely on
        // the window's own close state
    }

    void WindowSystem::SetVisible(bool visible)
    {
        if (!m_window) return;
        
        if (visible)
        {
            SDL_ShowWindow(m_window);
        }
        else
        {
            SDL_HideWindow(m_window);
        }
    }

    void WindowSystem::SetTitle(const std::string& title)
    {
        if (!m_window) return;
        
        m_title = title;
        SDL_SetWindowTitle(m_window, m_title.c_str());
    }
}