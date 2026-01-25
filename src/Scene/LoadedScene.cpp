#include "LoadedScene.h"
#include "SceneSerializer.h"
#include "Core.h"
#include <iostream>

namespace ENGINE
{
    LoadedScene::LoadedScene(CoreWeakPtr core, const std::string& sceneFilePath)
        : Scene(core)
        , m_sceneFilePath(sceneFilePath)
    {
    }

    void LoadedScene::Setup()
    {
        std::cout << "Loading LoadedScene from file: " << m_sceneFilePath << std::endl;

        if (m_sceneFilePath.empty())
        {
            std::cout << "LoadedScene::Setup: Scene file path is empty. Creating empty scene." << std::endl;
            MarkSetupComplete();
            return;
        }

        if (IsSetup())
        {
            std::cout << "LoadedScene::Setup: Scene already set up, skipping." << std::endl;
            return;
        }

        auto core = GetCore();
        if (core && core->GetActiveScene().get() == this)
        {
            if (!SceneSerializer::PopulateSceneFromFile(core->GetActiveScene(), m_sceneFilePath))
            {
                std::cerr << "LoadedScene::Setup: Failed to load scene from file." << std::endl;
                MarkSetupComplete();
                return;
            }
            
            std::cout << "LoadedScene: Scene populated from file. GameObjects will be processed after Setup()." << std::endl;
            std::cout << "LoadedScene: Loaded " << GetUIObjects().size() << " UIObjects" << std::endl;
            
            core->LoadUIObjectsFromScene();
            std::cout << "LoadedScene: Registered UIObjects with UISystem" << std::endl;
        }
        else
        {
            std::cerr << "LoadedScene::Setup: Scene is not the active scene, cannot populate." << std::endl;
            MarkSetupComplete();
            return;
        }

        MarkSetupComplete();
        std::cout << "LoadedScene loaded successfully" << std::endl;
    }

    void LoadedScene::Update(float deltaTime)
    {
        Scene::Update(deltaTime);
    }

    void LoadedScene::UpdateUI(float deltaTime)
    {
        Scene::UpdateUI(deltaTime);
    }
}
