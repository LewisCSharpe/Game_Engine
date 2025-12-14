#pragma once

#include "Core.h"
#include "Entity.h"
#include "TransformComponent.h"
#include "RenderComponent.h"
#include "WindowSystem.h"
#include "ShaderManager.h"
#include <memory>

/**
 * @brief Simple test game to verify basic rendering works
 */
class SimpleTestGame
{
public:
    SimpleTestGame();
    ~SimpleTestGame();

    void Initialize();
    void Run();
    void Update(float deltaTime);
    void Cleanup();

private:
    void CreateSimpleTestScene();

    std::shared_ptr<ENGINE::Core> m_core;
    std::shared_ptr<ENGINE::WindowSystem> m_windowSystem;
    std::shared_ptr<ENGINE::RenderSystem> m_renderSystem;
    std::shared_ptr<ENGINE::ShaderManager> m_shaderManager;

    bool m_running = false;
    float m_lastTime = 0.0f;
};