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

        // Populate this scene directly from file
        // We need to get a shared_ptr to this scene - we can get it from Core's active scene
        auto core = GetCore();
        if (core && core->GetActiveScene().get() == this)
        {
            // We are the active scene, so we can use GetActiveScene() to get shared_ptr
            if (!SceneSerializer::PopulateSceneFromFile(core->GetActiveScene(), m_sceneFilePath))
            {
                std::cerr << "EditorScene::Setup: Failed to load scene from file!" << std::endl;
                MarkSetupComplete();
                return;
            }
            
            // Note: GameObjects are added to m_gameObjectsToAdd and will be processed
            // by ProcessPendingGameObjects() which is called after Setup() in Core::SetActiveScene()
            // UIObjects need to be registered with UISystem after scene setup
            std::cout << "EditorScene: Scene populated from file. GameObjects will be processed after Setup()." << std::endl;
            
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
            // Fallback: if we're not the active scene, we can't populate directly
            // This shouldn't happen in normal flow, but handle it gracefully
            std::cerr << "EditorScene::Setup: Scene is not the active scene, cannot populate!" << std::endl;
            MarkSetupComplete();
            return;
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
