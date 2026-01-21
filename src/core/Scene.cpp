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

        // GameObjects are now managed by Core
        // Core will process m_gameObjectsToAdd and call Start() on them
        // We just mark the scene as started
        m_started = true;
    }

    void Scene::Update(float deltaTime)
    {
        // GameObjects are now managed by Core
        // Core's Update() will handle GameObject updates
        // This method can be overridden for scene-specific update logic
    }

    void Scene::UpdateUI(float deltaTime)
    {
        // Default implementation does nothing
        // Override in derived scenes to update UI elements even when paused
    }

    void Scene::Draw()
    {
        // Drawing is handled by RenderSystem, but we can add scene-specific drawing logic here if needed
    }

    void Scene::Cleanup()
    {
        // GameObjects are managed by Core, so we don't clean them up here
        // Core will clear its GameObjects when switching scenes
        // UIObjects are managed by Scene, so we clear them here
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
        // Generate unique name based on existing GameObjects in scene
        std::string uniqueName = GenerateUniqueGameObjectName();
        
        auto gameObject = std::make_shared<GameObject>(m_core, uniqueName);
        // Add default TransformComponent at position 0,0,0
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
        // Add GameObject to Core via m_gameObjectsToAdd
        // Core will manage GameObjects in its main loop
        auto core = m_core.lock();
        if (core)
        {
            core->AddGameObject(gameObject);
        }
        else
        {
            std::cerr << "Scene::AddGameObject: Core is null!" << std::endl;
        }
    }

    void Scene::RemoveGameObject(GameObjectPtr gameObject)
    {
        gameObject->Kill();
    }

    void Scene::RemoveDeadGameObjects()
    {
        // GameObjects are managed by Core, so we don't remove them here
        // Core will handle dead GameObject removal
    }

    const std::vector<GameObjectPtr>& Scene::GetGameObjects() const
    {
        // Return Core's GameObjects since they're managed there
        auto core = m_core.lock();
        if (core)
        {
            return core->GetGameObjects();
        }
        // Return empty vector if Core is null (shouldn't happen)
        static std::vector<GameObjectPtr> empty;
        return empty;
    }

    void Scene::Reset()
    {
        // Reset scene state without destroying GameObjects
        // This allows the scene to be restarted from the beginning
        m_started = false;
        // Note: We don't clear GameObjects here - they remain in the scene
        // but will be restarted when Start() is called again
        // m_setup remains true since resources are still loaded
    }

    void Scene::Restart()
    {
        // Reset scene state then start it fresh
        Reset();
        Start();
    }

    void Scene::Reload()
    {
        // CRITICAL: Reset scene-specific state first (like rotation, custom state, etc.)
        // This ensures all scene state is fresh before recreating GameObjects
        Reset();
        
        // Cleanup and re-setup the scene to restore original GameObject state
        // This is useful when returning to editor mode to restore original transforms
        Cleanup();
        auto core = m_core.lock();
        if (core)
        {
            // Core should be initialized if we're calling Reload (it's called during runtime)
            Setup();
            // Don't call Start() here - that will be called when needed
        }
    }

    UIObjectPtr Scene::CreateUIObject()
    {
        // Generate unique name based on existing UIObjects in scene
        std::string uniqueName = GenerateUniqueUIObjectName();
        
        auto uiObject = std::make_shared<UIObject>(m_core, uniqueName);
        // Add default UITransformComponent
        auto transform = uiObject->AddComponent<UITransformComponent>();
        
        // Ensure position starts at 0,0 with BottomLeft anchor
        transform->SetPosition(glm::vec2(0.0f, 0.0f));
        
        // Set default anchor to BottomLeft with current window size
        auto core = m_core.lock();
        if (core)
        {
            int windowWidth = 1280;  // Default fallback
            int windowHeight = 720;   // Default fallback
            
            auto windowSystem = core->GetWindowSystem();
            if (windowSystem)
            {
                windowWidth = windowSystem->GetWidth();
                windowHeight = windowSystem->GetHeight();
            }
            
            // Also check editor viewport size if in editor mode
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
        // Update all UIObject positions based on their anchors when window resizes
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
                
                // Sync position to button component if it exists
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
        // Recalculate anchor offsets from current positions (useful when switching window contexts)
        // This maintains relative positions when switching between editor and game windows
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
                
                // Sync position to button component if it exists
                auto buttonComponent = uiObject->GetComponent<UIButtonComponent>();
                if (buttonComponent)
                {
                    buttonComponent->SyncTransformToButton();
                }
            }
        }
    }
}