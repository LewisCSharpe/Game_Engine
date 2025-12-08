#include "RenderSystem.h"
#include "Window.h"
#include "Entity.h"
#include "TransformComponent.h"
#include <iostream>

namespace ENGINE
{
    RenderSystem::RenderSystem(std::shared_ptr<Window> window)
        : m_window(window)
        , m_clearColor(0.1f, 0.1f, 0.1f, 1.0f)
    {
        std::cout << "RenderSystem constructor called" << std::endl;
    }

    void RenderSystem::Initialize()
    {
        System::Initialize();
        std::cout << "RenderSystem Initialized" << std::endl;
    }

    void RenderSystem::Update(float deltaTime)
    {
        // Update logic for render system (e.g., LOD updates, frustum culling)
    }

    void RenderSystem::Render()
    {
        // Clear the window
        m_window->Clear(m_clearColor.r, m_clearColor.g, m_clearColor.b, m_clearColor.a);

        // Render all entities that have transform components
        for (auto& entity : m_entities)
        {
            if (entity->IsAlive() && entity->HasComponent<TransformComponent>())
            {
                // In a real implementation, you'd render the entity here
                // For now, we'll just mark that rendering happened
            }
        }

        // Swap buffers
        m_window->SwapBuffers();
    }

    void RenderSystem::Shutdown()
    {
        System::Shutdown();
        std::cout << "RenderSystem Shutdown" << std::endl;
    }

    void RenderSystem::SetClearColor(float r, float g, float b, float a)
    {
        m_clearColor = glm::vec4(r, g, b, a);
    }
}