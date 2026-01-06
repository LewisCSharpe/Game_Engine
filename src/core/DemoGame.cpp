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
    resourceLoader.LoadAllResources("assets");

    // Show what was loaded (optional)
    auto& resourceManager = ENGINE::ResourceManager::GetInstance();
    resourceManager.PrintResourceList();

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

    // ============================================================
    // POST-PROCESSING CONTROL
    // ============================================================
    // You can control post-processing here or anywhere in your game code:
    auto postProc = m_core->GetPostProcessingSystem();
    if (postProc)
    {
        // Enable/disable post-processing (default is enabled)
        postProc->SetEnabled(true);  // Set to false to disable
        
        // Adjust bloom effect intensity (0.0 = no bloom, 1.0 = full bloom)
        postProc->SetBloomIntensity(1.0f);
        
        // Adjust gamma correction (typical values: 2.0-2.4)
        postProc->SetGamma(2.2f);
        
        // Adjust bloom threshold (brightness threshold for bloom extraction)
        postProc->SetBloomThreshold(1.0f);
    }
    // ============================================================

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

    auto lavaEntity = m_core->CreateEntity();

    // Add transform
    auto transform = lavaEntity->AddComponent<ENGINE::TransformComponent>();
    transform->SetPosition(glm::vec3(0.0f));
    transform->SetScale(glm::vec3(3.0f));

    // Add render component with lava shader
    auto render = lavaEntity->AddComponent<ENGINE::RenderComponent>();
    render->SetModel("models/cube/CubePrimitive.obj");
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
    renderModel->SetModel("models/curuthers/curuthers.obj"); 
    renderModel->SetTexture("textures/curuthers/Whiskers_diffuse.png"); 

    std::cout << "\nLoading additional resources to demonstrate caching..." << std::endl;

    ////////////////////REMOVE TESTING////////////////////////////
     
    // Demonstrate caching - second call to same resource should be instant
    std::cout << "\nDemonstrating resource caching..." << std::endl;

    // First call loads from disk
    auto model1 = resourceManager.GetModel("models/cube/CubePrimitive.obj");

    // Second call returns cached version
    auto model2 = resourceManager.GetModel("models/cube/CubePrimitive.obj");

    if (model1 && model2 && model1.get() == model2.get())
    {
        std::cout << "Resource caching working correctly" << std::endl;
    }

    std::cout << "=== Test Scene Created ===" << std::endl;
}