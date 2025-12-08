#pragma once

#include <memory>
#include <vector>
#include <unordered_map>
#pragma once

#include <memory>
#include <vector>
#include <unordered_map>
#include <typeindex>
#include <algorithm>
#include <stdexcept>
#include <iostream>
#include <string>

namespace ENGINE
{
    // Forward declarations
    class Entity;
    class Component;
    class System;

    // Core Engine Singleton
    class EngineCore
    {
    public:
        static EngineCore& GetInstance();

        // Initialization
        void Initialize();
        void Shutdown();

        // Entity Management
        std::shared_ptr<Entity> CreateEntity();
        void DestroyEntity(std::shared_ptr<Entity> entity);

        // System Management
        template<typename T, typename... Args>
        std::shared_ptr<T> RegisterSystem(Args&&... args);

        template<typename T>
        std::shared_ptr<T> GetSystem();

        // Update Loop
        void Update(float deltaTime);
        void Render();

        // Getters
        bool IsRunning() const { return m_isRunning; }
        void Stop() { m_isRunning = false; }

        // Frame timing
        void StartFrame();
        float EndFrame();

    private:
        EngineCore();
        ~EngineCore();
        EngineCore(const EngineCore&) = delete;
        EngineCore& operator=(const EngineCore&) = delete;

    private:
        bool m_isRunning;
        std::vector<std::shared_ptr<Entity>> m_entities;
        std::vector<std::shared_ptr<System>> m_systems;
        float m_frameStartTime;
    };

    // Template Implementation
    template<typename T, typename... Args>
    std::shared_ptr<T> EngineCore::RegisterSystem(Args&&... args)
    {
        auto system = std::make_shared<T>(std::forward<Args>(args)...);
        m_systems.push_back(system);
        return system;
    }

    template<typename T>
    std::shared_ptr<T> EngineCore::GetSystem()
    {
        for (auto& system : m_systems)
        {
            auto casted = std::dynamic_pointer_cast<T>(system);
            if (casted)
            {
                return casted;
            }
        }
        return nullptr;
    }
}