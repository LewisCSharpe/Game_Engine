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
    class SceneManager;
    class WindowSystem;
    class RenderSystem;
    class PostProcessingSystem;
    class UISystem;
    class InputManager;
    class EditorSystem;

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
        void SetActiveScene(ScenePtr scene);
        ScenePtr GetActiveScene() const { return m_activeScene; }

        // Engine lifecycle
        void Initialize();  // Public Initialize - sets up SceneManager and loads initial scene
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

        // Mode switching
        void RequestReturnToEditor();  // Request to return to editor mode from game mode
        
        // Game state management
        void ResetGameState();         // Reset all game-specific state (pause, timers, etc.)
        void RestartActiveScene();     // Restart the active scene from scratch
        void ReloadActiveScene();      // Reload the active scene (cleanup and re-setup to restore original state)

        // Core getters
        bool IsRunning() const { return m_running; }
        const std::vector<GameObjectPtr>& GetGameObjects() const;
        std::shared_ptr<WindowSystem> GetWindowSystem() { return m_editorMode ? m_windowSystem : (m_gameWindowSystem ? m_gameWindowSystem : m_windowSystem); }
        std::shared_ptr<RenderSystem> GetRenderSystem() { return m_renderSystem; }
        std::shared_ptr<PostProcessingSystem> GetPostProcessingSystem() { return m_postProcessingSystem; }
        std::shared_ptr<UISystem> GetUISystem() { return m_uiSystem; }
        std::shared_ptr<InputManager> GetInputManager() { return m_inputManager; }
        std::shared_ptr<EditorSystem> GetEditorSystem() { return m_editorSystem; }

    private:
        Core(const std::string& windowTitle, int width, int height, const std::string& resourcePath);

        void ProcessEvents();
        void CalculateDeltaTime();
        void SwitchToGameMode();
        void SwitchToEditorMode();
        
        // Helper methods for context switching
        void SetupOpenGLContext(std::shared_ptr<WindowSystem> windowSystem);
        void InvalidateContextSpecificResources();

        // Engine systems
        std::shared_ptr<WindowSystem> m_windowSystem;
        std::shared_ptr<RenderSystem> m_renderSystem;
        std::shared_ptr<PostProcessingSystem> m_postProcessingSystem;
        std::shared_ptr<UISystem> m_uiSystem;
        std::shared_ptr<InputManager> m_inputManager;
        std::shared_ptr<EditorSystem> m_editorSystem;
        std::shared_ptr<SceneManager> m_sceneManager;

        // Scene management
        ScenePtr m_activeScene;
        
        // Legacy GameObject storage (kept for backwards compatibility, but delegates to scene if available)
        std::vector<GameObjectPtr> m_gameObjects;
        std::vector<GameObjectPtr> m_gameObjectsToAdd;

        // Timing
        float m_deltaTime = 0.0f;
        float m_currentTime = 0.0f;  // Game time (relative to game start, starts at 0)
        float m_lastFrameTime = 0.0f;
        float m_gameStartTime = 0.0f;  // Absolute SDL time when current game run started

        // Engine state
        bool m_running = false;
        bool m_started = false;
        bool m_initialized = false;
        bool m_paused = false;
        bool m_editorMode = true;  // Start in editor mode by default
        
        // Resource loading
        std::string m_resourcePath;
        
        // Window management
        std::shared_ptr<WindowSystem> m_gameWindowSystem;  // Separate window for game mode
    };

    using CorePtr = std::shared_ptr<Core>;
    using CoreWeakPtr = std::weak_ptr<Core>;
}
