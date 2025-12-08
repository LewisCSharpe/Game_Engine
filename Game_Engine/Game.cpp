// Game.cpp - Contains ONLY Game class implementation
#include "Game.h"
#include "Window.h"
#include "RenderSystem.h"
#include "InputSystem.h"
#include "EngineCore.h"
#include "Entity.h"
#include "TransformComponent.h"
#include <SDL2/SDL.h>
#include <iostream>

namespace ENGINE
{
    Game::Game()
        : m_running(false)
    {
        std::cout << "Game constructor called" << std::endl;
    }

    Game::~Game()
    {
        std::cout << "Game destructor called" << std::endl;
        Shutdown();
    }

    void Game::Initialize()
    {
        std::cout << "Game Initializing..." << std::endl;

        // Initialize engine
        EngineCore::GetInstance().Initialize();

        // Create window
        m_window = std::make_shared<Window>("Game Engine", 800, 600);
        if (!m_window->Initialize())
        {
            throw std::runtime_error("Failed to initialize window");
        }

        // Register systems
        m_renderSystem = EngineCore::GetInstance().RegisterSystem<RenderSystem>(m_window);
        m_inputSystem = EngineCore::GetInstance().RegisterSystem<InputSystem>();

        // Initialize systems
        m_renderSystem->Initialize();
        m_inputSystem->Initialize();

        // Create test scene
        CreateTestScene();

        m_running = true;
        std::cout << "Game Initialized!" << std::endl;
    }

    void Game::CreateTestScene()
    {
        auto entity = EngineCore::GetInstance().CreateEntity();
        entity->SetName("TestEntity");
        entity->AddComponent<TransformComponent>();

        std::cout << "Test scene created with entity: " << entity->GetName() << std::endl;
    }

    void Game::CreatePlayer()
    {
        auto player = EngineCore::GetInstance().CreateEntity();
        player->SetName("Player");
        auto transform = player->AddComponent<TransformComponent>();
        transform->SetPosition(glm::vec3(0.0f, 0.0f, 0.0f));

        std::cout << "Player created: " << player->GetName() << std::endl;
    }

    void Game::Run()
    {
        std::cout << "Game Running..." << std::endl;

        float deltaTime = 0.0f;
        const float targetFPS = 60.0f;
        const float frameTime = 1.0f / targetFPS;

        while (m_running && !m_inputSystem->GetQuit())
        {
            EngineCore::GetInstance().StartFrame();

            // Process input
            ProcessInput();

            // Update
            Update(deltaTime);

            // Render
            m_renderSystem->Render();

            // End frame and get delta time
            deltaTime = EngineCore::GetInstance().EndFrame();

            // Frame rate limiting
            float elapsed = deltaTime;
            if (elapsed < frameTime)
            {
                SDL_Delay(static_cast<Uint32>((frameTime - elapsed) * 1000.0f));
                deltaTime = frameTime;
            }
        }

        std::cout << "Game Stopped" << std::endl;
    }

    void Game::ProcessInput()
    {
        // Process input events - InputSystem updates in EngineCore::Update()
        // Example input handling
        if (m_inputSystem->GetKeyDown("escape"))
        {
            m_running = false;
        }
    }

    void Game::Update(float deltaTime)
    {
        // Update game logic
        EngineCore::GetInstance().Update(deltaTime);
    }

    void Game::Shutdown()
    {
        std::cout << "Game Shutting down..." << std::endl;

        m_running = false;

        if (m_renderSystem)
        {
            m_renderSystem->Shutdown();
        }

        if (m_inputSystem)
        {
            m_inputSystem->Shutdown();
        }

        EngineCore::GetInstance().Shutdown();

        std::cout << "Game Shutdown complete!" << std::endl;
    }
}