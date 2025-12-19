#include "DemoGame.h"
#include "RenderSystem.h"
#include "ResourceManager.h"
#include "ResourceLoader.h"
#include <iostream>
#include <SDL2/SDL.h>
#include <glm/gtc/matrix_transform.hpp>

SimpleTestGame::SimpleTestGame()
{
}

SimpleTestGame::~SimpleTestGame()
{
    Cleanup();
}

void SimpleTestGame::Initialize()
{
    std::cout << "Initializing Simple Test Game..." << std::endl;

    // Preload all resources
    std::cout << "\n=== Preloading Resources ===" << std::endl;
    auto& resourceLoader = ENGINE::ResourceLoader::GetInstance();
    resourceLoader.LoadAllResources("./Resources");

    // Create core engine with window
    m_core = ENGINE::Core::Create("Simple ECS Test", 800, 600);

    // Get engine systems
    m_windowSystem = m_core->GetWindowSystem();
    m_renderSystem = m_core->GetRenderSystem();

    // Set up camera
    glm::mat4 viewMatrix = glm::lookAt(
        glm::vec3(0.0f, 2.0f, 15.0f),  // Camera position
        glm::vec3(0.0f, 0.0f, 0.0f),   // Look at center
        glm::vec3(0.0f, 1.0f, 0.0f)    // Up vector
    );

    glm::mat4 projectionMatrix = glm::perspective(
        glm::radians(60.0f),
        m_windowSystem->GetAspectRatio(),
        0.1f,
        100.0f
    );

    m_renderSystem->SetViewMatrix(viewMatrix);
    m_renderSystem->SetProjectionMatrix(projectionMatrix);

    // Create game scene
    CreateSimpleTestScene();

    std::cout << "Simple Test Game Initialized Successfully!" << std::endl;
}

void SimpleTestGame::Run()
{
    Initialize();

    // Start the engine - this will run the main loop
    m_core->Run();

    Cleanup();
    std::cout << "Simple test game ended" << std::endl;
}

void SimpleTestGame::Update(float deltaTime)
{
    //// Game-specific update logic
    //// The core engine automatically updates all entities
    //std::cout << "game update" << std::endl;
    //// Simple rotation animation
    //static float rotation = 0.0f;
    //rotation += deltaTime * 45.0f; // 45 degrees per second

    //auto entities = m_core->GetEntities();
    //for (auto& entity : entities)
    //{
    //    auto transform = entity->GetComponent<ENGINE::TransformComponent>();
    //    if (transform)
    //    {
    //        // Rotate the cube
    //        std::cout << "set rotate" << std::endl;
    //        transform->SetRotation(glm::vec3(rotation, rotation * 0.5f, 0.0f));
    //    }
    //}
}

void SimpleTestGame::Cleanup()
{
    if (m_core)
    {
        m_core->Stop();
    }
    
    std::cout << "Simple Test Game Cleaned Up" << std::endl;
}

void SimpleTestGame::CreateSimpleTestScene()
{
    std::cout << "Creating Simple Test Scene..." << std::endl;

    // Get ResourceManager instance
    auto& resourceManager = ENGINE::ResourceManager::GetInstance();

    //try
    //{
    //    // Load shader through ResourceManager
    //    auto lavaShader = std::make_shared<ENGINE::Shader>(
    //        "./Resources/shaders/Lava-VS.vs",
    //        "./Resources/shaders/Lava-FS.fs");

    //    // Register shader with ResourceManager (instead of ShaderManager)
    //    resourceManager.RegisterShader("lava", lavaShader);
    //    std::cout << "Lava shader loaded and registered" << std::endl;
    //}
    //catch (const std::exception& e)
    //{
    //    std::cerr << "Failed to load shader: " << e.what() << std::endl;
    //    std::cerr << "Using default shader instead" << std::endl;
    //}

    // Create a testing cube
    //auto cube = m_core->CreateEntity();

    //auto transform = cube->AddComponent<ENGINE::TransformComponent>();
    //transform->SetPosition(glm::vec3(0.0f, 0.0f, 0.0f));
    //transform->SetScale(glm::vec3(2.0f, 2.0f, 2.0f));
    //transform->SetRotation(glm::vec3(0.0f, 0.0f, 0.0f));

    //auto render = cube->AddComponent<ENGINE::RenderComponent>();
    //render->SetModel("./Resources/models/cube/CubePrimitive.obj");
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
    render->SetModel("./Resources/models/cube/CubePrimitive.obj");
    render->SetShaderName("Lava");
    render->SetShader(resourceManager.GetShader(render->GetShaderName()));

    // Add ShaderUniformComponent for custom uniforms
    auto uniforms = lavaEntity->AddComponent<ENGINE::ShaderUniformComponent>();
    uniforms->SetShaderName(render->GetShaderName()); // These uniforms are for lava shader

    // Set dynamic time uniform (animates over time)
    uniforms->SetDynamicUniform<float>("uTime", [this]() { return m_core->GetScaledTime(5.0f); });


    // Create model
    auto curunthersModel = m_core->CreateEntity();

    auto transformModel = curunthersModel->AddComponent<ENGINE::TransformComponent>();
    transformModel->SetPosition(glm::vec3(5.0f, 0.0f, 0.0f));
    transformModel->SetScale(glm::vec3(0.5f));
    transformModel->SetRotation(glm::vec3(0.0f));
    
    auto renderModel = curunthersModel->AddComponent<ENGINE::RenderComponent>();
    renderModel->SetModel("./Resources/models/curuthers/curuthers.obj");
    renderModel->SetTexture("./Resources/images/curuthers/Whiskers_diffuse.png");

    std::cout << "\nLoading additional resources to demonstrate caching..." << std::endl;

    ////////////////////REMOVE TESTING////////////////////////////
     
    // Load same model multiple times (should only load once)
    auto& rm = ENGINE::ResourceManager::GetInstance();

    
    auto model1 = rm.GetModel("./Resources/models/cube/CubePrimitive.obj");
    auto model2 = rm.GetModel("./Resources/models/cube/CubePrimitive.obj"); // Should be cached

    if (model1 && model2 && model1.get() == model2.get())
    {
        std::cout << "Model caching working correctly (same pointer)" << std::endl;
    }
}