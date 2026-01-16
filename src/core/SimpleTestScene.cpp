#include "SimpleTestScene.h"
#include "ResourceManager.h"
#include "WindowSystem.h"
#include "UISystem.h"
#include "UIObject.h"
#include "UITransformComponent.h"
#include "UIButtonComponent.h"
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
                postProc->SetEnabled(true);  // Set to false to disable
                
                // Adjust bloom effect intensity (0.0 = no bloom, 1.0 = full bloom)
                postProc->SetBloomIntensity(1.0f);
                
                // Adjust gamma correction (typical values: 2.0-2.4)
                postProc->SetGamma(0.8f);
                
                // Adjust bloom threshold (brightness threshold for bloom extraction)
                postProc->SetBloomThreshold(1.0f);
            }
        }

        // Create camera GameObject
        CreateCamera();

        // Create game objects
        CreateLavaCube();
        CreateCuruthersModel();

        // Create UI buttons (UIObjects with UIButtonComponents)
        CreateUIButtons();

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

        auto moai = CreateGameObject();
        transform = moai->AddComponent<TransformComponent>();
        transform->SetPosition(glm::vec3(-5.0f, 0.0f, 0.0f));
        transform->SetScale(glm::vec3(0.5f));
        transform->SetRotation(glm::vec3(0.0f));

        render = moai->AddComponent<RenderComponent>();
        render->SetModel("models/moai/moai.obj");
        render->SetTexture("textures/moaiMat.png");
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

        // Update exit button position (bottom-right)
        // Position updates based on current window/view size in both game and editor modes
        if (m_exitButtonObject)
        {
            auto transform = m_exitButtonObject->GetComponent<UITransformComponent>();
            auto core = GetCore();
            if (transform && core)
            {
                auto windowSystem = core->GetWindowSystem();
                if (windowSystem)
                {
                    float padding = 20.0f;
                    int screenWidth = windowSystem->GetWidth();
                    glm::vec2 buttonSize = transform->GetSize();
                    transform->SetPosition(glm::vec2(
                        screenWidth - buttonSize.x - padding,
                        padding
                    ));
                }
            }
        }
    }

    void SimpleTestScene::UpdateUI(float deltaTime)
    {
        // Update pause button text based on pause state
        // This is called even when the game is paused
        // This allows pause menus and UI interactions to work while paused
        if (m_pauseButtonObject)
        {
            auto buttonComponent = m_pauseButtonObject->GetComponent<UIButtonComponent>();
            auto core = GetCore();
            if (buttonComponent && core)
            {
                if (core->IsPaused())
                {
                    buttonComponent->SetText("Paused");
                }
                else
                {
                    buttonComponent->SetText("Pause");
                }
            }
        }
    }

    void SimpleTestScene::Reset()
    {
        // Call base Reset() first
        Scene::Reset();
        
        // Clear UIObject references when resetting
        m_pauseButtonObject.reset();
        m_exitButtonObject.reset();
        
        // Reset scene-specific state
        m_rotation = 0.0f;  // Reset rotation to start from beginning
    }

    void SimpleTestScene::CreateUIButtons()
    {
        auto core = GetCore();
        if (!core)
        {
            return;
        }

        // Check if buttons already exist in the scene's UIObjects list
        // This prevents duplicates when scene is reloaded
        const auto& uiObjects = GetUIObjects();
        bool pauseButtonExists = false;
        bool exitButtonExists = false;
        
        for (const auto& uiObj : uiObjects)
        {
            if (!uiObj || !uiObj->IsAlive())
            {
                continue;
            }
            
            // Check if this UIObject has a UIButtonComponent (it's a button)
            auto buttonComponent = uiObj->GetComponent<UIButtonComponent>();
            if (buttonComponent)
            {
                // Check if it's our pause or exit button by checking the text
                std::string text = buttonComponent->GetText();
                if (text == "Pause" || text == "Paused")
                {
                    pauseButtonExists = true;
                    if (m_pauseButtonObject.get() != uiObj.get())
                    {
                        m_pauseButtonObject = uiObj;  // Update reference if it changed
                    }
                }
                else if (text == "Exit")
                {
                    exitButtonExists = true;
                    if (m_exitButtonObject.get() != uiObj.get())
                    {
                        m_exitButtonObject = uiObj;  // Update reference if it changed
                    }
                }
            }
        }
        
        // Only create buttons if they don't exist
        if (pauseButtonExists && exitButtonExists)
        {
            std::cout << "SimpleTestScene: UI buttons already exist in scene, skipping creation..." << std::endl;
            return;
        }
        
        // Clear references if buttons were destroyed
        if (!pauseButtonExists)
        {
            m_pauseButtonObject.reset();
        }
        if (!exitButtonExists)
        {
            m_exitButtonObject.reset();
        }

        // Create pause button UIObject (bottom-left)
        m_pauseButtonObject = CreateUIObject();
        
        // Add UITransformComponent
        auto pauseTransform = m_pauseButtonObject->AddComponent<UITransformComponent>();
        pauseTransform->SetPosition(glm::vec2(20.0f, 20.0f));
        pauseTransform->SetSize(glm::vec2(120.0f, 40.0f));
        
        // Add UIButtonComponent
        auto pauseButton = m_pauseButtonObject->AddComponent<UIButtonComponent>();
        pauseButton->SetText("Pause");
        pauseButton->SetColor(glm::vec4(0.3f, 0.5f, 0.3f, 1.0f));
        pauseButton->SetHoverColor(glm::vec4(0.4f, 0.6f, 0.4f, 1.0f));
        pauseButton->SetPressedColor(glm::vec4(0.2f, 0.4f, 0.2f, 1.0f));
        
        // Set pause/resume toggle functionality
        pauseButton->SetOnClick([core]() {
            if (core)
            {
                std::cout << "Pause button pressed" << std::endl;
                core->SetPaused(!core->IsPaused());
            }
        });

        // Create exit button UIObject (bottom-right)
        m_exitButtonObject = CreateUIObject();
        
        // Add UITransformComponent
        auto exitTransform = m_exitButtonObject->AddComponent<UITransformComponent>();
        exitTransform->SetSize(glm::vec2(100.0f, 40.0f));
        
        // Position will be set in Update() based on current window/view size
        // Initial position set to bottom-right
        auto windowSystem = core->GetWindowSystem();
        if (windowSystem)
        {
            float padding = 20.0f;
            int screenWidth = windowSystem->GetWidth();
            exitTransform->SetPosition(glm::vec2(screenWidth - 100.0f - padding, padding));
        }
        else
        {
            exitTransform->SetPosition(glm::vec2(20.0f, 20.0f)); // Fallback position
        }
        
        // Add UIButtonComponent
        auto exitButton = m_exitButtonObject->AddComponent<UIButtonComponent>();
        exitButton->SetText("Exit");
        exitButton->SetColor(glm::vec4(0.7f, 0.3f, 0.3f, 1.0f));
        exitButton->SetHoverColor(glm::vec4(0.8f, 0.4f, 0.4f, 1.0f));
        exitButton->SetPressedColor(glm::vec4(0.6f, 0.2f, 0.2f, 1.0f));
        
        // Set exit functionality - return to editor instead of quitting
        exitButton->SetOnClick([core]() {
            if (core)
            {
                std::cout << "Exit button pressed - returning to editor" << std::endl;
                core->RequestReturnToEditor();
            }
        });

        std::cout << "SimpleTestScene: UI buttons created" << std::endl;
    }
}