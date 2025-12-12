#include "DemoGame.h"
#include "RenderSystem.h"
#include "TimeManager.h"
#include <iostream>
#include <SDL2/SDL.h>
#include <glm/gtc/matrix_transform.hpp>

SimpleTestGame::SimpleTestGame()
    : m_lastTime(0.0f)
{
}

SimpleTestGame::~SimpleTestGame()
{
    Cleanup();
}

void SimpleTestGame::Initialize()
{
    std::cout << "Initializing Simple Test Game..." << std::endl;

    // Initialize SDL and create window
    m_window = std::make_unique<ENGINE::WindowSystem>("Simple ECS Test", 800, 600);
    if (!m_window->Initialize())
    {
        std::cerr << "Failed to initialize window system!" << std::endl;
        return;
    }

    // Create core ECS system
    m_core = ENGINE::Core::Create();

    m_shaderManager = std::make_shared<ENGINE::ShaderManager>();

    // Create simple test scene
    CreateSimpleTestScene();

    // Start the ECS system
    m_core->Start();

    m_running = true;
    m_lastTime = SDL_GetTicks() / 1000.0f;
    std::cout << "Simple Test Game Initialized Successfully!" << std::endl;
}

void SimpleTestGame::Run()
{
    Initialize();

    if (!m_running)
    {
        std::cerr << "Failed to initialize game!" << std::endl;
        return;
    }

    std::cout << "\nStarting simple test game loop..." << std::endl;

    // Create render system
    ENGINE::RenderSystem renderSystem;
    renderSystem.Initialize(m_window->GetWidth(), m_window->GetHeight());

    // Simple fixed camera
    glm::mat4 viewMatrix = glm::lookAt(
        glm::vec3(0.0f, 2.0f, 15.0f),  // Camera position
        glm::vec3(0.0f, 0.0f, 0.0f),   // Look at center
        glm::vec3(0.0f, 1.0f, 0.0f)    // Up vector
    );

    glm::mat4 projectionMatrix = glm::perspective(
        glm::radians(60.0f),
        m_window->GetAspectRatio(),0.1f, 100.0f );

    renderSystem.SetViewMatrix(viewMatrix);
    renderSystem.SetProjectionMatrix(projectionMatrix);

    while (m_running && !m_window->ShouldClose())
    {
        // Handle window events
        m_window->HandleEvents();

        // Calculate delta time
        float currentTime = SDL_GetTicks() / 1000.0f;
        float deltaTime = currentTime - m_lastTime;
        m_lastTime = currentTime;

        // Cap delta time
        if (deltaTime > 0.1f) deltaTime = 0.1f;

        // Update game logic
        Update(deltaTime);

        // Render
        renderSystem.Clear(0.2f, 0.3f, 0.4f, 1.0f);
        renderSystem.DrawEntities(m_core->GetEntities());

        // Update window
        m_window->SwapBuffers();

        // Small delay
        SDL_Delay(16);
    }

    Cleanup();
    std::cout << "Simple test game loop ended" << std::endl;
}

void SimpleTestGame::Update(float deltaTime)
{
    m_core->Update(deltaTime);

    // Simple rotation animation
    static float rotation = 0.0f;
    rotation += deltaTime * 45.0f; // 45 degrees per second

    auto entities = m_core->GetEntities();
    for (auto& entity : entities)
    {
        auto transform = entity->GetComponent<ENGINE::TransformComponent>();
        if (transform)
        {
            // Rotate the cube
            transform->SetRotation(glm::vec3(rotation, rotation * 0.5f, 0.0f));
        }
    }
}

void SimpleTestGame::Cleanup()
{
    if (m_core)
    {
        m_core->Stop();
    }

    m_window.reset();

    std::cout << "Simple Test Game Cleaned Up" << std::endl;
}

void SimpleTestGame::CreateSimpleTestScene()
{
    std::cout << "Creating Simple Test Scene..." << std::endl;

    try
    {
        auto lavaShader = std::make_shared<ENGINE::Shader>(
            "./Resources/shaders/Lava-VS.vs",
            "./Resources/shaders/Lava-FS.fs");

        m_shaderManager->RegisterShader("lava", lavaShader);
        std::cout << "Lava shader loaded" << std::endl;
    }
    catch (const std::exception& e)
    {
        std::cerr << "Failed to shader: " << e.what() << std::endl;
        std::cerr << "Using default shader instead" << std::endl;
    }

    // Create a testing cube
    //auto cube = m_core->CreateEntity();

    //auto transform = cube->AddComponent<ENGINE::TransformComponent>();
    //transform->SetPosition(glm::vec3(0.0f, 0.0f, 0.0f));
    //transform->SetScale(glm::vec3(2.0f, 2.0f, 2.0f));
    //transform->SetRotation(glm::vec3(0.0f, 0.0f, 0.0f));

    //auto render = cube->AddComponent<ENGINE::RenderComponent>();
    //render->SetModel("./Resources/primitives/cube/CubePrimitive.obj");
    //render->SetShaderName("lava");
    //render->SetShader(m_shaderManager->GetShader(render->GetShaderName()));
    ////render->SetTexture("./Resources/images/testingTexture.png");
    ////render->SetColor(glm::vec4(1.0f, 0.5f, 0.2f, 1.0f)); // Orange

    auto lavaEntity = m_core->CreateEntity();

    // Add transform
    auto transform = lavaEntity->AddComponent<ENGINE::TransformComponent>();
    transform->SetPosition(glm::vec3(0.0f));
    transform->SetScale(glm::vec3(3.0f));

    // Add render component with lava shader
    auto render = lavaEntity->AddComponent<ENGINE::RenderComponent>();
    render->SetModel("./Resources/primitives/cube/CubePrimitive.obj");
    render->SetShaderName("lava");
    render->SetShader(m_shaderManager->GetShader(render->GetShaderName()));

    // Add ShaderUniformComponent for custom uniforms
    auto uniforms = lavaEntity->AddComponent<ENGINE::ShaderUniformComponent>();
    uniforms->SetShaderName(render->GetShaderName()); // These uniforms are for lava shader

    // Set dynamic time uniform (animates over time)
    uniforms->SetDynamicUniform<float>("uTime", []() { return ENGINE::TimeManager::GetInstance().GetScaledTime(5.0f); });


    // Create model
    /*auto curunthersModel = m_core->CreateEntity();

    auto transform = curunthersModel->AddComponent<ENGINE::TransformComponent>();
    transform->SetPosition(glm::vec3(0.0f, 0.0f, 0.0f));
    transform->SetScale(glm::vec3(2.0f, 2.0f, 2.0f));
    transform->SetRotation(glm::vec3(0.0f, 0.0f, 0.0f));
    
    auto render = curunthersModel->AddComponent<ENGINE::RenderComponent>();
    render->SetModel("./Resources/models/curuthers/curuthers.obj");
    render->SetTexture("./Resources/models/curuthers/Whiskers_diffuse.png");*/
}