#pragma once

#include <memory>
#include <vector>
#include <typeindex>
#include <unordered_map>
#include <functional>
#include <algorithm>
#include <iostream>
#include <string>
#include <type_traits>

namespace ENGINE
{
    // Forward declarations
    class GameObject;
    class Component;
    class Scene;
    class WindowSystem;
    class RenderSystem;
    class PostProcessingSystem;
    class UISystem;
    class InputManager;

    // Smart pointer aliases
    using GameObjectPtr = std::shared_ptr<GameObject>;
    using ComponentPtr = std::shared_ptr<Component>;
    using ScenePtr = std::shared_ptr<Scene>;

    // Component type ID
    using ComponentTypeId = std::type_index;

    /*
     * Singleton core class managing the ECS system
     */
    class Core : public std::enable_shared_from_this<Core>
    {
    public:
        static std::shared_ptr<Core> Create(const std::string& windowTitle = "Engine", int width = 800, int height = 600, const std::string& resourcePath = "assets");

        ~Core();

        // GameObject management (delegates to active scene if available)
        GameObjectPtr CreateGameObject();
        void AddGameObject(GameObjectPtr gameObject);
        void RemoveGameObject(GameObjectPtr gameObject);
        void RemoveDeadGameObjects();

        // Scene management
        template<typename T, typename... Args>
        ScenePtr CreateScene(Args&&... args);
        void SetActiveScene(ScenePtr scene);
        ScenePtr GetActiveScene() const { return m_activeScene; }

        // Engine lifecycle
        void Start();
        void Run();
        void Stop();

        // Frame updates
        void Update(float deltaTime);
        void Draw();

        // Time management
        float GetDeltaTime() const { return m_deltaTime; }
        float GetCurrentTime() const { return m_currentTime; }
        float GetScaledTime(float speed) const { return m_currentTime * speed; }

        // Pause management
        void SetPaused(bool paused) { m_paused = paused; }
        bool IsPaused() const { return m_paused; }

        // Core getters
        bool IsRunning() const { return m_running; }
        const std::vector<GameObjectPtr>& GetGameObjects() const;
        std::shared_ptr<WindowSystem> GetWindowSystem() { return m_windowSystem; }
        std::shared_ptr<RenderSystem> GetRenderSystem() { return m_renderSystem; }
        std::shared_ptr<PostProcessingSystem> GetPostProcessingSystem() { return m_postProcessingSystem; }
        std::shared_ptr<UISystem> GetUISystem() { return m_uiSystem; }
        std::shared_ptr<InputManager> GetInputManager() { return m_inputManager; }

    private:
        Core(const std::string& windowTitle, int width, int height, const std::string& resourcePath);

        void Initialize();
        void ProcessEvents();
        void CalculateDeltaTime();

        // Engine systems
        std::shared_ptr<WindowSystem> m_windowSystem;
        std::shared_ptr<RenderSystem> m_renderSystem;
        std::shared_ptr<PostProcessingSystem> m_postProcessingSystem;
        std::shared_ptr<UISystem> m_uiSystem;
        std::shared_ptr<InputManager> m_inputManager;

        // Scene management
        ScenePtr m_activeScene;
        
        // Legacy GameObject storage (kept for backwards compatibility, but delegates to scene if available)
        std::vector<GameObjectPtr> m_gameObjects;
        std::vector<GameObjectPtr> m_gameObjectsToAdd;

        // Timing
        float m_deltaTime = 0.0f;
        float m_currentTime = 0.0f;
        float m_lastFrameTime = 0.0f;

        // Engine state
        bool m_running = false;
        bool m_started = false;
        bool m_initialized = false;
        bool m_paused = false;
        
        // Resource loading
        std::string m_resourcePath;
    };

    using CorePtr = std::shared_ptr<Core>;
    using CoreWeakPtr = std::weak_ptr<Core>;
}

#include "Scene.h"  // Include Scene.h for template implementation

namespace ENGINE
{
    // Template implementation for CreateScene (must be after Scene.h include)
    template<typename T, typename... Args>
    ScenePtr Core::CreateScene(Args&&... args)
    {
        static_assert(std::is_base_of<Scene, T>::value, "T must be derived from Scene");
        auto scene = std::make_shared<T>(weak_from_this(), std::forward<Args>(args)...);
        return scene;
    }
}
