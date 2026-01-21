#include "EditorScene.h"
#include "SceneSerializer.h"
#include "Core.h"
#include "RenderSystem.h"
#include "CameraComponent.h"
#include "UITransformComponent.h"
#include "UIButtonComponent.h"
#include "WindowSystem.h"
#include <iostream>

namespace ENGINE
{
    EditorScene::EditorScene(CoreWeakPtr core, const std::string& sceneFilePath)
        : Scene(core)
        , m_sceneFilePath(sceneFilePath)
    {
    }

    void EditorScene::Setup()
    {
        std::cout << "Loading EditorScene from file: " << m_sceneFilePath << std::endl;

        if (m_sceneFilePath.empty())
        {
            std::cout << "EditorScene::Setup: Scene file path is empty! Creating empty scene." << std::endl;
            MarkSetupComplete();
            return;
        }

        // Check if already set up (avoid double-loading)
        if (IsSetup())
        {
            std::cout << "EditorScene::Setup: Scene already set up, skipping." << std::endl;
            return;
        }

        // Check if scene is already populated (to avoid double-population)
        // This can happen if DeserializeScene() already populated it
        bool alreadyPopulated = !GetGameObjects().empty() || !GetUIObjects().empty();
        
        // Populate this scene directly from file
        // We need to get a shared_ptr to this scene - we can get it from Core's active scene
        auto core = GetCore();
        if (core && core->GetActiveScene().get() == this)
        {
            // Only populate if not already populated
            if (!alreadyPopulated)
            {
                // We are the active scene, so we can use GetActiveScene() to get shared_ptr
                if (!SceneSerializer::PopulateSceneFromFile(core->GetActiveScene(), m_sceneFilePath))
                {
                    std::cerr << "EditorScene::Setup: Failed to load scene from file!" << std::endl;
                    MarkSetupComplete();
                    return;
                }
                
                // Note: GameObjects are added to m_gameObjectsToAdd and will be processed
                // by ProcessPendingGameObjects() which is called after Setup() in Core::Initialize()
                // UIObjects need to be registered with UISystem after scene setup
                std::cout << "EditorScene: Scene populated from file. GameObjects will be processed after Setup()." << std::endl;
            }
            else
            {
                std::cout << "EditorScene: Scene already populated, skipping population." << std::endl;
            }
            
            std::cout << "EditorScene: Loaded " << GetUIObjects().size() << " UIObjects" << std::endl;
            
            // Register UIObjects with UISystem
            if (core)
            {
                core->LoadUIObjectsFromScene();
                std::cout << "EditorScene: Registered UIObjects with UISystem" << std::endl;
            }
        }
        else
        {
            // Fallback: create temp scene and copy objects (old approach)
            auto tempScene = SceneSerializer::DeserializeScene(m_sceneFilePath, GetWeakCore());
            if (!tempScene)
            {
                std::cerr << "EditorScene::Setup: Failed to load scene from file!" << std::endl;
                MarkSetupComplete();
                return;
            }

            // Copy GameObjects and UIObjects from temp scene to this scene
            const auto& gameObjects = tempScene->GetGameObjects();
            for (const auto& gameObject : gameObjects)
            {
                if (gameObject && gameObject->IsAlive())
                {
                    AddGameObject(gameObject);
                }
            }

            const auto& uiObjects = tempScene->GetUIObjects();
            for (const auto& uiObject : uiObjects)
            {
                if (uiObject && uiObject->IsAlive())
                {
                    AddUIObject(uiObject);
                }
            }
            
            // Find and set camera
            if (core)
            {
                const auto& loadedGameObjects = GetGameObjects();
                for (const auto& gameObject : loadedGameObjects)
                {
                    if (gameObject && gameObject->IsAlive() && gameObject->HasComponent<CameraComponent>())
                    {
                        auto renderSystem = core->GetRenderSystem();
                        if (renderSystem)
                        {
                            renderSystem->SetActiveCamera(gameObject);
                            std::cout << "EditorScene: Set camera '" << gameObject->GetName() << "' as active camera" << std::endl;
                        }
                        break;
                    }
                }
            }
        }

        MarkSetupComplete();
        std::cout << "EditorScene loaded successfully" << std::endl;
    }

    void EditorScene::Update(float deltaTime)
    {
        // Call base scene update
        Scene::Update(deltaTime);
        
        // UI anchor system now handles positioning automatically
        // No need for hardcoded button positioning here
    }

    void EditorScene::UpdateUI(float deltaTime)
    {
        // UI updates are now handled by scripts attached to UI components
        // Call base class implementation if needed
        Scene::UpdateUI(deltaTime);
    }
}
