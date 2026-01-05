#include "Core.h"
#include "Entity.h"
#include "WindowSystem.h"
#include "RenderSystem.h"

#include <algorithm>
#include <SDL2/SDL.h>

namespace ENGINE
{
    Core::Core(const std::string& windowTitle, int width, int height)
    {
        // Create engine systems
        m_windowSystem = std::make_shared<WindowSystem>(windowTitle, width, height);
        m_renderSystem = std::make_shared<RenderSystem>();
    }

    Core::~Core()
    {
        Stop();
        std::cout << "Engine Core destroyed" << std::endl;
    }

    std::shared_ptr<Core> Core::Create(const std::string& windowTitle, int width, int height)
    {
        return std::shared_ptr<Core>(new Core(windowTitle, width, height));
    }

    void Core::Initialize()
    {
        if (m_initialized) return;

        std::cout << "=======================================" << std::endl;
        std::cout << "    ENGINE - Initializing Systems" << std::endl;
        std::cout << "=======================================" << std::endl;

        // Initialize window system
        if (!m_windowSystem->Initialize())
        {
            throw std::runtime_error("Failed to initialize window system!");
        }

        // Initialize render system with window dimensions
        m_renderSystem->Initialize(m_windowSystem->GetWidth(), m_windowSystem->GetHeight());

        m_initialized = true;
        std::cout << "Engine systems initialized successfully" << std::endl;
    }

    void Core::Start()
    {
        if (m_started) return;

        // Add pending entities
        for (auto& entity : m_entitiesToAdd)
        {
            m_entities.push_back(entity);
        }
        m_entitiesToAdd.clear();

        // Start all entities
        for (auto& entity : m_entities)
        {
            entity->Start();
        }

        m_started = true;
        m_running = true;

        std::cout << "Engine started successfully" << std::endl;
        std::cout << "=======================================" << std::endl;
    }

    void Core::Run()
    {
        if (!m_initialized)
        {
            Initialize();
        }

        if (!m_started)
        {
            Start();
        }

        std::cout << "Starting engine main loop..." << std::endl;

        // Initialize timing
        m_lastFrameTime = SDL_GetTicks() / 1000.0f;

        // Main engine loop
        while (m_running && !m_windowSystem->ShouldClose())
        {
            // Calculate delta time
            CalculateDeltaTime();

            // Process window events
            ProcessEvents();

            // Update game logic
            Update(m_deltaTime);

            // Render frame
            Draw();

            // Swap buffers
            m_windowSystem->SwapBuffers();

            // capping framerate TODO
        }

        std::cout << "Engine main loop ended" << std::endl;
    }

    void Core::Stop()
    {
        m_running = false;

        // Cleanup all entities
        for (auto& entity : m_entities)
        {
            entity->OnDestroy();
        }
        m_entities.clear();

        std::cout << "Engine stopped" << std::endl;
    }

    void Core::CalculateDeltaTime()
    {
        float currentTime = SDL_GetTicks() / 1000.0f;
        m_deltaTime = currentTime - m_lastFrameTime;
        m_currentTime = currentTime;
        m_lastFrameTime = currentTime;

        // Cap delta time to avoid spiral of death
        if (m_deltaTime > 0.1f)
        {
            m_deltaTime = 0.1f;
        }
    }

    void Core::ProcessEvents()
    {
        m_windowSystem->HandleEvents();
    }

    void Core::Update(float deltaTime)
    {
        if (!m_running) return;

        // Add pending entities
        for (auto& entity : m_entitiesToAdd)
        {
            m_entities.push_back(entity);
            if (m_started)
            {
                entity->Start();
            }
        }
        m_entitiesToAdd.clear();

        //////////////////////////////REMOVE  TESTING////////////////////////////////////////
        static float rotation = 0.0f;
        rotation += deltaTime * 45.0f; // 45 degrees per second
        for (auto& entity : m_entities)
        {
            auto transform = entity->GetComponent<ENGINE::TransformComponent>();
            if (transform)
            {
                // Rotate the cube
                transform->SetRotation(glm::vec3(rotation, rotation * 0.5f, 0.0f));
            }
        }
        //////////////////////////////REMOVE  TESTING////////////////////////////////////////

        // Update all alive entities
        for (auto& entity : m_entities)
        {
            if (entity->IsAlive())
            {
                entity->Update(deltaTime);
            }
        }

        // Remove dead entities
        RemoveDeadEntities();
    }

    void Core::Draw()
    {
        if (!m_running) return;

        // Clear screen
        m_windowSystem->Clear(0.2f, 0.3f, 0.4f, 1.0f);
        
        // Draw all entities using render system
        m_renderSystem->DrawEntities(m_entities);
    }

    EntityPtr Core::CreateEntity()
    {
        auto entity = std::make_shared<Entity>(weak_from_this());
        AddEntity(entity);
        return entity;
    }

    void Core::AddEntity(EntityPtr entity)
    {
        m_entitiesToAdd.push_back(entity);
    }

    void Core::RemoveEntity(EntityPtr entity)
    {
        entity->Kill();
    }

    void Core::RemoveDeadEntities()
    {
        m_entities.erase(
            std::remove_if(m_entities.begin(), m_entities.end(),
                [](const EntityPtr& entity) {
                    return !entity->IsAlive();
                }),
            m_entities.end()
        );
    }
}