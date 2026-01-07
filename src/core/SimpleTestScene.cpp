#include "SimpleTestScene.h"
#include "ResourceManager.h"
#include "WindowSystem.h"
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>

namespace ENGINE
{
    SimpleTestScene::SimpleTestScene(CoreWeakPtr core)
        : Scene(core)
    {
    }

    void SimpleTestScene::Setup()
    {
        std::cout << "Creating Simple Test Scene..." << std::endl;

        // Setup post-processing
        auto core = GetCore();
        if (core)
        {
            auto postProc = core->GetPostProcessingSystem();
            if (postProc)
            {
                // Enable/disable post-processing (default is enabled)
                postProc->SetEnabled(false);  // Set to false to disable
                
                // Adjust bloom effect intensity (0.0 = no bloom, 1.0 = full bloom)
                postProc->SetBloomIntensity(1.0f);
                
                // Adjust gamma correction (typical values: 2.0-2.4)
                postProc->SetGamma(2.2f);
                
                // Adjust bloom threshold (brightness threshold for bloom extraction)
                postProc->SetBloomThreshold(1.0f);
            }
        }

        // Create camera GameObject
        CreateCamera();

        // Create game objects
        CreateLavaCube();
        CreateCuruthersModel();

        // Mark setup as complete
        MarkSetupComplete();

        std::cout << "=== Test Scene Created ===" << std::endl;
    }

    void SimpleTestScene::CreateCamera()
    {
        // Create camera GameObject
        auto cameraObject = CreateGameObject();

        // Add TransformComponent for camera position and rotation
        auto transform = cameraObject->AddComponent<TransformComponent>();
        transform->SetPosition(glm::vec3(0.0f, 0.0f, 15.0f));
        // Set initial rotation: X=pitch (up/down), Y=yaw (left/right), Z=roll (usually 0 for cameras)
        transform->SetRotation(glm::vec3(0.0f, -90.0f, 0.0f));  // Slight downward angle, facing forward

        // Add CameraComponent
        auto camera = cameraObject->AddComponent<CameraComponent>();
        camera->SetFOV(50.0f);
        camera->SetNearFar(0.1f, 100.0f);
        
        // Use ROTATION mode: camera orientation controlled by TransformComponent rotation
        // This allows you to control camera using Euler angles (0-360 degrees on X, Y, Z)
        // Rotation is now handled directly via TransformComponent, not through CameraComponent::Rotate()
        //camera->SetControlMode(CameraComponent::ROTATION);
        
        // Alternative: Use LOOK_AT mode for cases where you want to point at a specific position
        //camera->SetControlMode(CameraComponent::LOOK_AT);
        //camera->SetLookAt(glm::vec3(0.0f, 0.0f, 0.0f));
        
        camera->SetUpVector(glm::vec3(0.0f, 1.0f, 0.0f));
        
        // Ensure vectors are updated with the correct position/rotation
        camera->UpdateVectors();

        // Set aspect ratio based on window dimensions
        auto core = GetCore();
        if (core)
        {
            auto windowSystem = core->GetWindowSystem();
            if (windowSystem)
            {
                float aspect = windowSystem->GetAspectRatio();
                camera->SetAspectRatio(aspect);
            }
        }
    }

    void SimpleTestScene::CreateLavaCube()
    {
        // Get ResourceManager instance
        auto& resourceManager = ResourceManager::GetInstance();

        auto lavaCube = CreateGameObject();

        // Add transform
        auto transform = lavaCube->AddComponent<TransformComponent>();
        transform->SetPosition(glm::vec3(0.0f));
        transform->SetScale(glm::vec3(3.0f));

        // Add render component with lava shader
        auto render = lavaCube->AddComponent<RenderComponent>();
        render->SetModel("models/cube/CubePrimitive.obj");
        render->SetShaderName("Lava");
        auto lavaShader = resourceManager.GetShader("Lava");
        if (!lavaShader)
        {
            std::cerr << "SimpleTestScene: Warning - Lava shader not found!" << std::endl;
        }
        render->SetShader(lavaShader);

        // Add ShaderUniformComponent for custom uniforms
        auto uniforms = lavaCube->AddComponent<ShaderUniformComponent>();
        uniforms->SetShaderName(render->GetShaderName()); // These uniforms are for lava shader

        // Set dynamic time uniform (animates over time)
        auto core = GetCore();
        if (core)
        {
            uniforms->SetDynamicUniform<float>("uTime", [core]() { return core->GetScaledTime(5.0f); });
        }
    }

    void SimpleTestScene::CreateCuruthersModel()
    {
        auto curuthersObject = CreateGameObject();

        auto transform = curuthersObject->AddComponent<TransformComponent>();
        transform->SetPosition(glm::vec3(5.0f, 0.0f, 0.0f));
        transform->SetScale(glm::vec3(0.5f));
        transform->SetRotation(glm::vec3(0.0f));
        
        auto render = curuthersObject->AddComponent<RenderComponent>();
        render->SetModel("models/curuthers/curuthers.obj"); 
        render->SetTexture("textures/curuthers/Whiskers_diffuse.png");
    }

    void SimpleTestScene::Update(float deltaTime)
    {
        // Call base scene update first
        Scene::Update(deltaTime);

        // Apply rotation animation to all GameObjects (like original DemoGame code)
        static float rotation = 0.0f;
        rotation += deltaTime * 45.0f; // 45 degrees per second
        
        for (auto& gameObject : GetGameObjects())
        {
            if (!gameObject->GetComponent<CameraComponent>())
            {
                auto transform = gameObject->GetComponent<TransformComponent>();
                if (transform)
                {
                    // Rotate all objects
                    transform->SetRotation(glm::vec3(rotation, rotation * 0.5f, 0.0f));
                }
            }
        }
    }
}