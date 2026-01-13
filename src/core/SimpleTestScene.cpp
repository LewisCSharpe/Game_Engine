#include "SimpleTestScene.h"
#include "ResourceManager.h"
#include "WindowSystem.h"
#include "UISystem.h"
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

        // Reset scene-specific state to ensure fresh start
        // This is important when Setup() is called during Reload()
        m_rotation = 0.0f;

        // Setup post-processing
        auto core = GetCore();
        if (core)
        {
            // Set font size for UI text (you can change this value)
            auto uiSystem = core->GetUISystem();
            if (uiSystem)
            {
                //uiSystem->SetFontSize(48); // Change this to adjust font size
            }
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

        // NOTE: GUI buttons are created when switching to game mode
        // This ensures UISystem is initialized in the game context before creating buttons
        // CreateGUIButtons() will be called from Core::SwitchToGameMode()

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
        transform->SetRotation(glm::vec3(0.0f, -90.0f, 0.0f)); 

        // Add CameraComponent
        auto camera = cameraObject->AddComponent<CameraComponent>();
        camera->SetFOV(50.0f);
        camera->SetNearFar(0.1f, 100.0f);
        
        // Use ROTATION mode: camera orientation controlled by TransformComponent rotation
        // This allows you to control camera using Euler angles (0-360 degrees on X, Y, Z)
        // Rotation is now handled directly via TransformComponent, not through CameraComponent::Rotate()
        //camera->SetControlMode(CameraComponent::ROTATION);
        
        // Alternative: Use LOOK_AT mode for cases where you want to point at a specific position
        camera->SetControlMode(CameraComponent::LOOK_AT);
        camera->SetLookAt(glm::vec3(0.0f, 0.0f, 0.0f));
        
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
        m_rotation += deltaTime * 45.0f; // 45 degrees per second
        
        for (auto& gameObject : GetGameObjects())
        {
            if (!gameObject->GetComponent<CameraComponent>())
            {
                auto transform = gameObject->GetComponent<TransformComponent>();
                if (transform)
                {
                    // Rotate all objects
                    transform->SetRotation(glm::vec3(m_rotation, m_rotation * 0.5f, 0.0f));
                }
            }
        }

        // Update GUI buttons (also called in UpdateUI when paused)
        UpdateGUIButtons();
    }

    void SimpleTestScene::UpdateUI(float deltaTime)
    {
        // Update GUI buttons - this is called even when the game is paused
        // This allows pause menus and UI interactions to work while paused
        UpdateGUIButtons();
    }

    void SimpleTestScene::Reset()
    {
        // Call base Reset() first
        Scene::Reset();
        
        // Reset scene-specific state
        m_rotation = 0.0f;  // Reset rotation to start from beginning
    }

    void SimpleTestScene::CreateGUIButtons()
    {
        auto core = GetCore();
        if (!core)
        {
            return;
        }

        auto uiSystem = core->GetUISystem();
        if (!uiSystem)
        {
            std::cerr << "SimpleTestScene: UISystem not available!" << std::endl;
            return;
        }
        
        // Check if UISystem is initialized (should be initialized in game context)
        if (!uiSystem->IsInitialized())
        {
            std::cerr << "SimpleTestScene: UISystem not initialized! Cannot create buttons." << std::endl;
            return;
        }
        
        // Check if buttons already exist to avoid duplicates
        if (m_pauseButton || m_exitButton)
        {
            std::cout << "SimpleTestScene: GUI buttons already created, skipping..." << std::endl;
            return;
        }

        // Pause button (bottom-left)
        m_pauseButton = std::make_shared<GUIButton>();
        m_pauseButton->SetPosition(glm::vec2(20.0f, 20.0f));
        m_pauseButton->SetSize(glm::vec2(120.0f, 40.0f));
        m_pauseButton->SetText("Pause");
        //m_pauseButton->SetFontSize(100);
        m_pauseButton->SetColor(glm::vec4(0.3f, 0.5f, 0.3f, 1.0f));
        m_pauseButton->SetHoverColor(glm::vec4(0.4f, 0.6f, 0.4f, 1.0f));
        m_pauseButton->SetPressedColor(glm::vec4(0.2f, 0.4f, 0.2f, 1.0f));
        
        // Set pause/resume toggle functionality
        m_pauseButton->SetOnClick([core]() {
            if (core)
            {
                std::cout << "Pause button pressed" << std::endl;
                core->SetPaused(!core->IsPaused());
            }
        });
        
        uiSystem->AddButton(m_pauseButton);

        // Exit button (bottom-right) - position will be set in Update based on screen size
        m_exitButton = std::make_shared<GUIButton>();
        m_exitButton->SetSize(glm::vec2(100.0f, 40.0f));
        m_exitButton->SetText("Exit");
        m_exitButton->SetColor(glm::vec4(0.7f, 0.3f, 0.3f, 1.0f));
        m_exitButton->SetHoverColor(glm::vec4(0.8f, 0.4f, 0.4f, 1.0f));
        m_exitButton->SetPressedColor(glm::vec4(0.6f, 0.2f, 0.2f, 1.0f));
        
        // Set exit functionality - return to editor instead of quitting
        m_exitButton->SetOnClick([core]() {
            if (core)
            {
                std::cout << "Exit button pressed - returning to editor" << std::endl;
                core->RequestReturnToEditor();
            }
        });
        
        uiSystem->AddButton(m_exitButton);

        std::cout << "SimpleTestScene: GUI buttons created" << std::endl;
    }

    void SimpleTestScene::ClearGUIButtons()
    {
        auto core = GetCore();
        if (core)
        {
            auto uiSystem = core->GetUISystem();
            if (uiSystem)
            {
                // Remove buttons from UISystem
                if (m_pauseButton)
                {
                    // UISystem doesn't have RemoveButton, so we'll just clear our references
                    // The buttons will be cleaned up when UISystem is cleaned up
                }
                if (m_exitButton)
                {
                    // Same as above
                }
            }
        }
        
        // Clear button references so they can be recreated
        m_pauseButton.reset();
        m_exitButton.reset();
        
        std::cout << "SimpleTestScene: GUI buttons cleared" << std::endl;
    }

    void SimpleTestScene::UpdateGUIButtons()
    {
        auto core = GetCore();
        if (!core)
        {
            return;
        }

        // Update exit button position (bottom-right)
        if (m_exitButton)
        {
            auto windowSystem = core->GetWindowSystem();
            if (windowSystem)
            {
                float padding = 20.0f;
                int screenWidth = windowSystem->GetWidth();
                m_exitButton->SetPosition(glm::vec2(
                    screenWidth - m_exitButton->GetSize().x - padding,
                    padding
                ));
            }
        }

        // Update pause button text based on pause state
        if (m_pauseButton)
        {
            if (core->IsPaused())
            {
                m_pauseButton->SetText("Paused");
            }
            else
            {
                m_pauseButton->SetText("Pause");
            }
        }
    }
}