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
#include <SDL2/SDL.h>

namespace ENGINE
{
    // Forward declarations
    class GameObject;
    class UIObject;
    class Component;
    class Scene;
    class SceneManager;
    class WindowSystem;
    class RenderSystem;
    class PostProcessingSystem;
    class UISystem;
    class InputManager;
    class EditorSystem;
    class PhysicsSystem;
    class LightingSystem;
    class AudioSystem;

    // Smart pointer aliases
    using GameObjectPtr = std::shared_ptr<GameObject>;
    using UIObjectPtr = std::shared_ptr<UIObject>;
    using ComponentPtr = std::shared_ptr<Component>;
    using ScenePtr = std::shared_ptr<Scene>;

    // Component type ID
    using ComponentTypeId = std::type_index;

    /**
     * @brief Singleton core class managing the ECS system
     */
    class Core : public std::enable_shared_from_this<Core>
    {
    public:
        /**
         * @brief Create core instance
         */
        static std::shared_ptr<Core> Create(const std::string& windowTitle = "Engine", int width = 800, int height = 600, const std::string& resourcePath = "assets");

        ~Core();

        /**
         * @brief Create new GameObject
         */
        GameObjectPtr CreateGameObject();
        /**
         * @brief Add GameObject to scene
         */
        void AddGameObject(GameObjectPtr gameObject);
        /**
         * @brief Remove GameObject from scene
         */
        void RemoveGameObject(GameObjectPtr gameObject);
        /**
         * @brief Remove all dead GameObjects
         */
        void RemoveDeadGameObjects();

        /**
         * @brief Create new UIObject
         */
        UIObjectPtr CreateUIObject();
        /**
         * @brief Add UIObject to scene
         */
        void AddUIObject(UIObjectPtr uiObject);
        /**
         * @brief Remove UIObject from scene
         */
        void RemoveUIObject(UIObjectPtr uiObject);
        /**
         * @brief Remove all dead UIObjects
         */
        void RemoveDeadUIObjects();

        /**
         * @brief Set active scene
         */
        void SetActiveScene(ScenePtr scene);
        /**
         * @brief Get active scene
         */
        ScenePtr GetActiveScene() const { return m_activeScene; }

        /**
         * @brief Initialize engine sytems
         */
        void Initialize();
        /**
         * @brief Start engine
         */
        void Start();
        /**
         * @brief Run main loop
         */
        void Run();
        /**
         * @brief Stop engine
         */
        void Stop();

        /**
         * @brief Update engine systems
         */
        void Update(float deltaTime);
        /**
         * @brief Draw all entities
         */
        void Draw();

        /**
         * @brief Get delta time
         */
        float GetDeltaTime() const { return m_deltaTime; }
        /**
         * @brief Get current game time
         */
        float GetCurrentTime() const { return m_currentTime; }
        /**
         * @brief Get scaled time
         */
        float GetScaledTime(float speed) const { return m_currentTime * speed; }

        /**
         * @brief Set pause state
         */
        void SetPaused(bool paused) { m_paused = paused; }
        /**
         * @brief Check if paused
         */
        bool IsPaused() const { return m_paused; }

        /**
         * @brief Request to return to editor mode
         */
        void RequestReturnToEditor();
        /**
         * @brief Request to exit application
         */
        void RequestExit();
        
        /**
         * @brief Reset all game-specific state
         */
        void ResetGameState();
        /**
         * @brief Restart active scene from scratch
         */
        void RestartActiveScene();
        /**
         * @brief Reload active scene
         */
        void ReloadActiveScene();

        /**
         * @brief Check if engine is running
         */
        bool IsRunning() const { return m_running; }
        /**
         * @brief Check if in editor mode
         */
        bool IsEditorMode() const { return m_editorMode; }
        /**
         * @brief Get all GameObjects
         */
        const std::vector<GameObjectPtr>& GetGameObjects() const;
        /**
         * @brief Get all UIObjects
         */
        const std::vector<UIObjectPtr>& GetUIObjects() const;
        /**
         * @brief Get window system
         */
        std::shared_ptr<WindowSystem> GetWindowSystem() { return m_editorMode ? m_windowSystem : (m_gameWindowSystem ? m_gameWindowSystem : m_windowSystem); }
        /**
         * @brief Get render system
         */
        std::shared_ptr<RenderSystem> GetRenderSystem() { return m_renderSystem; }
        /**
         * @brief Get post-processing system
         */
        std::shared_ptr<PostProcessingSystem> GetPostProcessingSystem() { return m_postProcessingSystem; }
        /**
         * @brief Get UI system
         */
        std::shared_ptr<UISystem> GetUISystem() { return m_uiSystem; }
        /**
         * @brief Get input manager
         */
        std::shared_ptr<InputManager> GetInputManager() { return m_inputManager; }
        /**
         * @brief Get editor system
         */
        std::shared_ptr<EditorSystem> GetEditorSystem() { return m_editorSystem; }
        /**
         * @brief Get scene manager
         */
        std::shared_ptr<SceneManager> GetSceneManager() { return m_sceneManager; }
        /**
         * @brief Get physics system
         */
        std::shared_ptr<PhysicsSystem> GetPhysicsSystem() { return m_physicsSystem; }
        /**
         * @brief Get lighting system
         */
        std::shared_ptr<LightingSystem> GetLightingSystem() { return m_lightingSystem; }
        /**
         * @brief Get audio system
         */
        std::shared_ptr<AudioSystem> GetAudioSystem() { return m_audioSystem; }
        /**
         * @brief Get weak pointer to core
         */
        std::weak_ptr<Core> GetWeakCore() { return std::weak_ptr<Core>(shared_from_this()); }
        
        /**
         * @brief Load UIObjects from active scene
         */
        void LoadUIObjectsFromScene();

        /**
         * @brief Find UIObject by name
         */
        UIObjectPtr GetUIObjectByName(const std::string& name) const;
        
        /**
         * @brief Clear all script instances from components
         */
        void ClearAllScriptInstances();

    private:
        Core(const std::string& windowTitle, int width, int height, const std::string& resourcePath);

        /**
         * @brief Process SDL events
         */
        void ProcessEvents();
        /**
         * @brief Calculate delta time
         */
        void CalculateDeltaTime();
        /**
         * @brief Switch to game mode
         */
        void SwitchToGameMode();
        /**
         * @brief Switch to editor mode
         */
        void SwitchToEditorMode();
        
        /**
         * @brief Handle mode switching logic
         */
        void HandleModeSwitching();
        /**
         * @brief Update editor mode
         */
        void UpdateEditorMode();
        /**
         * @brief Update game mode
         */
        void UpdateGameMode();
        
        /**
         * @brief Process pending GameObjects
         */
        void ProcessPendingGameObjects();
        
        /**
         * @brief Process pending UIObjects
         */
        void ProcessPendingUIObjects();
        
        /**
         * @brief Setup OpenGL context
         */
        void SetupOpenGLContext(std::shared_ptr<WindowSystem> windowSystem);
        /**
         * @brief Invalidate context-specific resources
         */
        void InvalidateContextSpecificResources();
        
        /**
         * @brief Cap frame rate to target FPS
         */
        void CapFrameRate();

        std::shared_ptr<WindowSystem> m_windowSystem;
        std::shared_ptr<RenderSystem> m_renderSystem;
        std::shared_ptr<PostProcessingSystem> m_postProcessingSystem;
        std::shared_ptr<UISystem> m_uiSystem;
        std::shared_ptr<InputManager> m_inputManager;
        std::shared_ptr<EditorSystem> m_editorSystem;
        std::shared_ptr<SceneManager> m_sceneManager;
        std::shared_ptr<PhysicsSystem> m_physicsSystem;
        std::shared_ptr<LightingSystem> m_lightingSystem;
        std::shared_ptr<AudioSystem> m_audioSystem;

        ScenePtr m_activeScene;
        
        std::vector<GameObjectPtr> m_gameObjects;
        std::vector<GameObjectPtr> m_gameObjectsToAdd;

        std::vector<UIObjectPtr> m_uiObjects;
        std::vector<UIObjectPtr> m_uiObjectsToAdd;

        float m_deltaTime = 0.0f;
        float m_currentTime = 0.0f;  // Game time (relative to game start, starts at 0)
        float m_lastFrameTime = 0.0f;
        float m_gameStartTime = 0.0f;  // Absolute SDL time when current game run started
        
        static constexpr double TARGET_FRAME_TIME = 1.0 / 60.0;  // Target frame time in seconds
        Uint64 m_lastFrameCounter = 0;  
        Uint64 m_performanceFrequency = 0;

        bool m_running = false;
        bool m_started = false;
        bool m_initialized = false;
        bool m_paused = false;
        bool m_editorMode = true;  
        bool m_stopped = false; 
        
        std::string m_resourcePath;
        
        std::shared_ptr<WindowSystem> m_gameWindowSystem;  // Separate window for game mode
    };

    using CorePtr = std::shared_ptr<Core>;
    using CoreWeakPtr = std::weak_ptr<Core>;
}
