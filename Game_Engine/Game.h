#pragma once

#include "EngineCore.h"
#include <memory>

namespace ENGINE
{
    class Window;
    class RenderSystem;
    class InputSystem;

    class Game
    {
    public:
        Game();
        ~Game();

        void Initialize();
        void Run();
        void Shutdown();

        void CreateTestScene();
        void CreatePlayer();

    private:
        void Update(float deltaTime);
        void ProcessInput();

    private:
        bool m_running;
        std::shared_ptr<Window> m_window;
        std::shared_ptr<RenderSystem> m_renderSystem;
        std::shared_ptr<InputSystem> m_inputSystem;
    };
}