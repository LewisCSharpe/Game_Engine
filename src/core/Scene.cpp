#include "Scene.h"
#include "WindowSystem.h"
#include "EditorSystem.h"
#include "TransformComponent.h"
#include "UITransformComponent.h"
#include "UIButtonComponent.h"

namespace ENGINE
{
    Scene::Scene(CoreWeakPtr core) : m_core(core), m_setup(false)
    {
    }

    Scene::~Scene()
    {
        Cleanup();
    }

    void Scene::Start()
    {
        if (m_started) return;
        m_started = true;
    }

    void Scene::Update(float deltaTime)
    {
    }

    void Scene::UpdateUI(float deltaTime)
    {
    }

    void Scene::Draw()
    {
    }

    void Scene::Cleanup()
    {
        for (auto& uiObject : m_uiObjects)
        {
            if (uiObject)
            {
                uiObject->OnDestroy();
            }
        }
        m_uiObjects.clear();
        m_started = false;
        m_setup = false;
    }

    GameObjectPtr Scene::CreateGameObject()
    {
        // generate unique name based on existing GameObjects in scene
        std::string uniqueName = GenerateUniqueGameObjectName();
        auto gameObject = std::make_shared<GameObject>(m_core, uniqueName);
        gameObject->AddComponent<TransformComponent>();
        AddGameObject(gameObject);
        return gameObject;
    }
    
    std::string Scene::GenerateUniqueGameObjectName() const
    {
        const auto& gameObjects = GetGameObjects();
        int count = 0;
        std::string baseName = "GameObject";
        std::string candidateName = baseName + "_0";
        
        // Find the first available name
        while (true)
        {
            bool nameExists = false;
            for (const auto& gameObject : gameObjects)
            {
                if (gameObject && gameObject->IsAlive() && gameObject->GetName() == candidateName)
                {
                    nameExists = true;
                    break;
                }
            }
            
            if (!nameExists)
            {
                return candidateName;
            }
            
            count++;
            candidateName = baseName + "_" + std::to_string(count);
        }
    }

    void Scene::AddGameObject(GameObjectPtr gameObject)
    {
        auto core = m_core.lock();
        if (core)
        {
            core->AddGameObject(gameObject);
        }
    }

    void Scene::RemoveGameObject(GameObjectPtr gameObject)
    {
        gameObject->Kill();
    }

    void Scene::RemoveDeadGameObjects()
    {
    }

    const std::vector<GameObjectPtr>& Scene::GetGameObjects() const
    {
        auto core = m_core.lock();
        if (core)
        {
            return core->GetGameObjects();
        }
        static std::vector<GameObjectPtr> empty;
        return empty;
    }

    void Scene::Reset()
    {
        m_started = false;
    }

    void Scene::Restart()
    {
        Reset();
        Start();
    }

    void Scene::Reload()
    {
        Reset();
        
        // Cleanup and re-setup the scene to restore original GameObject state
        Cleanup();
        auto core = m_core.lock();
        if (core)
        {
            Setup();
        }
    }

    UIObjectPtr Scene::CreateUIObject()
    {
        // Generate unique name based on existing UIObjects in scene
        std::string uniqueName = GenerateUniqueUIObjectName();
        auto uiObject = std::make_shared<UIObject>(m_core, uniqueName);
        auto transform = uiObject->AddComponent<UITransformComponent>();
        transform->SetPosition(glm::vec2(0.0f, 0.0f));
        
        auto core = m_core.lock();
        if (core)
        {
            int windowWidth = 1280;
            int windowHeight = 720;
            
            auto windowSystem = core->GetWindowSystem();
            if (windowSystem)
            {
                windowWidth = windowSystem->GetWidth();
                windowHeight = windowSystem->GetHeight();
            }
            
            if (core->IsEditorMode())
            {
                auto editorSystem = core->GetEditorSystem();
                if (editorSystem)
                {
                    int viewportWidth, viewportHeight;
                    editorSystem->GetSceneViewSize(viewportWidth, viewportHeight);
                    if (viewportWidth > 0 && viewportHeight > 0)
                    {
                        windowWidth = viewportWidth;
                        windowHeight = viewportHeight;
                    }
                }
            }
            
            if (windowWidth > 0 && windowHeight > 0)
            {
                transform->SetAnchor(
                    UITransformComponent::Anchor::BottomLeft,
                    windowWidth,
                    windowHeight
                );
            }
        }
        
        AddUIObject(uiObject);
        return uiObject;
    }
    
    std::string Scene::GenerateUniqueUIObjectName() const
    {
        const auto& uiObjects = GetUIObjects();
        int count = 0;
        std::string baseName = "UIObject";
        std::string candidateName = baseName + "_0";
        
        // Find the first available name
        while (true)
        {
            bool nameExists = false;
            for (const auto& uiObject : uiObjects)
            {
                if (uiObject && uiObject->IsAlive() && uiObject->GetName() == candidateName)
                {
                    nameExists = true;
                    break;
                }
            }
            
            if (!nameExists)
            {
                return candidateName;
            }
            
            count++;
            candidateName = baseName + "_" + std::to_string(count);
        }
    }

    void Scene::AddUIObject(UIObjectPtr uiObject)
    {
        if (uiObject)
        {
            m_uiObjects.push_back(uiObject);
        }
    }

    void Scene::RemoveUIObject(UIObjectPtr uiObject)
    {
        if (uiObject)
        {
            uiObject->Kill();
        }
    }

    void Scene::RemoveDeadUIObjects()
    {
        m_uiObjects.erase(
            std::remove_if(m_uiObjects.begin(), m_uiObjects.end(),
                [](const UIObjectPtr& uiObject) {
                    return !uiObject || !uiObject->IsAlive();
                }),
            m_uiObjects.end()
        );
    }

    const std::vector<UIObjectPtr>& Scene::GetUIObjects() const
    {
        return m_uiObjects;
    }

    void Scene::UpdateUIAnchors(int windowWidth, int windowHeight)
    {
        for (auto& uiObject : m_uiObjects)
        {
            if (!uiObject || !uiObject->IsAlive())
            {
                continue;
            }
            
            auto transform = uiObject->GetComponent<UITransformComponent>();
            if (transform)
            {
                transform->UpdatePositionFromAnchor(windowWidth, windowHeight);
                auto buttonComponent = uiObject->GetComponent<UIButtonComponent>();
                if (buttonComponent)
                {
                    buttonComponent->SyncTransformToButton();
                }
            }
        }
    }

    void Scene::RecalculateUIAnchors(int windowWidth, int windowHeight)
    {
        for (auto& uiObject : m_uiObjects)
        {
            if (!uiObject || !uiObject->IsAlive())
            {
                continue;
            }
            
            auto transform = uiObject->GetComponent<UITransformComponent>();
            if (transform)
            {
                transform->RecalculateAnchorOffset(windowWidth, windowHeight);
                auto buttonComponent = uiObject->GetComponent<UIButtonComponent>();
                if (buttonComponent)
                {
                    buttonComponent->SyncTransformToButton();
                }
            }
        }
    }
}