#include "EngineCore.h"
#include "Entity.h"
#include "System.h"
#include <SDL2/SDL.h>

namespace ENGINE
{
    EngineCore& EngineCore::GetInstance()
    {
        static EngineCore instance;
        return instance;
    }

    EngineCore::EngineCore()
        : m_isRunning(false)
        , m_frameStartTime(0.0f)
    {
    }

    EngineCore::~EngineCore()
    {
        Shutdown();
    }

    void EngineCore::Initialize()
    {
        std::cout << "EngineCore Initializing..." << std::endl;

        // Initialize SDL
        if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) < 0)
        {
            throw std::runtime_error("SDL initialization failed: " + std::string(SDL_GetError()));
        }

        m_isRunning = true;
        std::cout << "EngineCore Initialized!" << std::endl;
    }

    void EngineCore::Shutdown()
    {
        std::cout << "EngineCore Shutting down..." << std::endl;
        m_isRunning = false;

        // Destroy all entities
        m_entities.clear();

        // Shutdown all systems
        for (auto& system : m_systems)
        {
            system->Shutdown();
        }
        m_systems.clear();

        SDL_Quit();
        std::cout << "EngineCore Shutdown complete!" << std::endl;
    }

    std::shared_ptr<Entity> EngineCore::CreateEntity()
    {
        auto entity = std::make_shared<Entity>();
        m_entities.push_back(entity);
        return entity;
    }

    void EngineCore::DestroyEntity(std::shared_ptr<Entity> entity)
    {
        if (!entity) return;

        auto it = std::remove(m_entities.begin(), m_entities.end(), entity);
        if (it != m_entities.end())
        {
            m_entities.erase(it, m_entities.end());
        }
    }

    void EngineCore::StartFrame()
    {
        m_frameStartTime = static_cast<float>(SDL_GetTicks());
    }

    float EngineCore::EndFrame()
    {
        float currentTime = static_cast<float>(SDL_GetTicks());
        float deltaTime = (currentTime - m_frameStartTime) / 1000.0f;

        // Cap delta time to prevent spiral of death
        if (deltaTime > 0.1f) deltaTime = 0.1f;

        return deltaTime;
    }

    void EngineCore::Update(float deltaTime)
    {
        // Update all systems
        for (auto& system : m_systems)
        {
            system->Update(deltaTime);
        }

        // Update all entities
        for (auto& entity : m_entities)
        {
            if (entity->IsAlive())
            {
                entity->Update(deltaTime);
            }
        }

        // Remove dead entities
        m_entities.erase(
            std::remove_if(m_entities.begin(), m_entities.end(),
                [](const std::shared_ptr<Entity>& entity) {
                    return !entity->IsAlive();
                }),
            m_entities.end()
        );
    }

    void EngineCore::Render()
    {
        // Render all systems
        for (auto& system : m_systems)
        {
            system->Render();
        }

        // Render all entities
        for (auto& entity : m_entities)
        {
            if (entity->IsAlive())
            {
                entity->Render();
            }
        }
    }
}