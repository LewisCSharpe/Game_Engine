#include "Core.h"
#include "GameObject.h"
#include "UIObject.h"
#include "Scene.h"
#include "SceneManager.h"
#include "EditorScene.h"
#include "SceneSerializer.h"
#include "ResourceLoader.h"
#include "ResourceManager.h"
#include "WindowSystem.h"
#include "RenderSystem.h"
#include "PostProcessingSystem.h"
#include "UISystem.h"
#include "InputManager.h"
#include "EditorSystem.h"
#include "PhysicsSystem.h"
#include "LightingSystem.h"
#include "AudioSystem.h"
#include "RenderTexture.h"
#include "ScriptRegistry.h"
#include "ScriptLoader.h"
#include "EngineAPI.h"
#include "ScriptComponent.h"
#include "UIButtonComponent.h"
#include <imgui_impl_sdl2.h>
#include <GL/glew.h>

#include <algorithm>
#include <SDL2/SDL.h>
#include <iostream>

namespace ENGINE
{
    Core::Core(const std::string& windowTitle, int width, int height, const std::string& resourcePath)
        : m_resourcePath(resourcePath)
    {
        // Create engine systems
        m_windowSystem = std::make_shared<WindowSystem>(windowTitle, width, height);
        m_renderSystem = std::make_shared<RenderSystem>();
        m_postProcessingSystem = std::make_shared<PostProcessingSystem>();
        m_uiSystem = std::make_shared<UISystem>();
        m_inputManager = std::make_shared<InputManager>();
        m_physicsSystem = std::make_shared<PhysicsSystem>();
        m_lightingSystem = std::make_shared<LightingSystem>();
        m_audioSystem = std::make_shared<AudioSystem>();
        // SceneManager will be created in Initialize() after Core is fully managed by shared_ptr
        // EditorSystem will be created after Core is fully constructed (in Initialize)
    }

    Core::~Core()
    {
        // Stop should have already been called explicitly
        // Only call if somehow it hasn't been stopped yet (safety check)
        if (m_running)
        {
            Stop();
        }
        
        // EditorSystem shutdown is handled in Stop(), but ensure it's shut down
        // before destroying (in case Stop() wasn't called)
        if (m_editorSystem)
        {
            // Shutdown is idempotent (safe to call multiple times)
            m_editorSystem->Shutdown();
        }
        
        std::cout << "Engine Core destroyed" << std::endl;
    }

    std::shared_ptr<Core> Core::Create(const std::string& windowTitle, int width, int height, const std::string& resourcePath)
    {
        return std::shared_ptr<Core>(new Core(windowTitle, width, height, resourcePath));
    }

    void Core::Initialize()
    {
        if (m_initialized) return;

        // Initialize Engine API first so scripts can use it
        ENGINE::Engine::Initialize(shared_from_this());

        std::cout << "=======================================" << std::endl;
        std::cout << "    ENGINE - Initializing Systems" << std::endl;
        std::cout << "=======================================" << std::endl;

        // Create SceneManager instance now that Core is fully managed by shared_ptr
        // This must happen before we use shared_from_this() or weak_from_this()
        if (!m_sceneManager)
        {
            m_sceneManager = std::make_shared<SceneManager>(shared_from_this());
        }

        // Initialize window system first (creates OpenGL context)
        // This must happen before loading resources that require OpenGL (fonts, textures)
        if (!m_windowSystem->Initialize())
        {
            throw std::runtime_error("Failed to initialize window system!");
        }

        // Initialize audio system BEFORE loading resources
        // Audio files need SDL_mixer to be initialized to determine format support
        if (!m_audioSystem->Initialize())
        {
            std::cerr << "Warning: Failed to initialize audio system" << std::endl;
        }

        // Load resources after OpenGL is initialized
        // This allows fonts and other OpenGL-dependent resources to be preloaded and cached
        std::cout << "\n=== Preloading Resources ===" << std::endl;
        auto& resourceLoader = ResourceLoader::GetInstance();
        resourceLoader.LoadAllResources(m_resourcePath);

        // Show what was loaded (optional)
        auto& resourceManager = ResourceManager::GetInstance();
        resourceManager.PrintResourceList();

        // Initialize render system with window dimensions
        int width = m_windowSystem->GetWidth();
        int height = m_windowSystem->GetHeight();
        m_renderSystem->Initialize(width, height);

        // Initialize post-processing system
        m_postProcessingSystem->Initialize(width, height);

        // Initialize UISystem in editor mode (needed for viewing UIObjects in editor)
        // UISystem will be reinitialized in game mode with game window context
        if (m_editorMode)
        {
            m_uiSystem->Initialize(weak_from_this());
        }
        // NOTE: UISystem will be reinitialized in SwitchToGameMode() when the game window is created
        // This ensures fonts/textures are created in the correct context

        // Initialize physics system
        m_physicsSystem->Initialize(weak_from_this());

        // Create and initialize editor system (after Core is fully constructed)
        if (m_editorMode)
        {
            m_editorSystem = std::make_shared<EditorSystem>(weak_from_this());
            if (!m_editorSystem->Initialize())
            {
                throw std::runtime_error("Failed to initialize editor system!");
            }
        }

        // Load user scripts from DLLs in assets/scripts directory
        // These are compiled separately and can be hot-reloaded during development
        auto& scriptLoader = ScriptLoader::GetInstance();
        std::string scriptsRelativePath = m_resourcePath + "/scripts";
        std::string userScriptsPath = resourceManager.ResolvePath(scriptsRelativePath);
        scriptLoader.LoadScriptsFromDirectory(userScriptsPath);

        // Register and load initial scene through SceneManager
        std::cout << "\n=== Registering and Loading Initial Scene ===" << std::endl;
        // Use EditorScene for both editor and game modes - scenes are loaded from .scene JSON files
        // Get the first scene from ResourceManager, or create a blank scene if none exist
        auto scenePaths = resourceManager.GetAllScenePaths();
        
        std::string defaultScenePath;
        if (!scenePaths.empty())
        {
            defaultScenePath = scenePaths[0];
            std::cout << "Loading first scene from ResourceManager: " << defaultScenePath << std::endl;
        }
        else
        {
            std::cout << "No scenes found in ResourceManager, creating blank scene" << std::endl;
        }
        
        auto editorScene = std::make_shared<EditorScene>(weak_from_this(), defaultScenePath);
        // Set as active scene directly (before Setup so it can add GameObjects)
        SetActiveScene(editorScene);
        editorScene->Setup();
        // Start the scene
        editorScene->Start();
        ProcessPendingGameObjects();
        // Set current scene file path in editor system (if in editor mode)
        if (m_editorSystem)
        {
            m_editorSystem->SetCurrentSceneFilePath(defaultScenePath);
        }

        m_initialized = true;
        std::cout << "Engine systems initialized successfully" << std::endl;
    }

    void Core::Start()
    {
        if (m_started) return;

        // Setup active scene if available and not yet set up (resources are now loaded)
        if (m_activeScene && m_initialized)
        {
            // Setup scene now that resources are loaded (if not already set up)
            // Setup() will create GameObjects and add them to Core via AddGameObject()
            // Setup() will also create UIObjects in the scene
            if (!m_activeScene->IsSetup())
            {
                m_activeScene->Setup();
            }
            m_activeScene->Start();
            // Process pending GameObjects after scene setup
            ProcessPendingGameObjects();
            // Load UIObjects from scene into UISystem (only if UISystem is initialized)
            // UISystem should be initialized in Initialize() for editor mode, or in SwitchToGameMode() for game mode
            if (m_uiSystem && m_uiSystem->IsInitialized())
            {
                LoadUIObjectsFromScene();
                // Process pending UIObjects
                ProcessPendingUIObjects();
            }
            else
            {
                std::cout << "Core::Start: UISystem not initialized, skipping UIObject loading" << std::endl;
            }
        }
        else
        {
            // Legacy: Process pending game objects
            ProcessPendingGameObjects();
        }

        m_started = true;
        m_running = true;

        std::cout << "Engine started successfully" << std::endl;
        std::cout << "=======================================" << std::endl;
    }

    void Core::ProcessPendingGameObjects()
    {
        // Move GameObjects from m_gameObjectsToAdd to m_gameObjects
        // Check for duplicates to prevent adding the same GameObject twice
        for (auto& gameObject : m_gameObjectsToAdd)
        {
            // Check if this GameObject is already in m_gameObjects
            bool alreadyExists = false;
            for (const auto& existing : m_gameObjects)
            {
                if (existing.get() == gameObject.get())
                {
                    alreadyExists = true;
                    std::cerr << "Warning: Attempted to add duplicate GameObject to Core" << std::endl;
                    break;
                }
            }
            
            if (!alreadyExists)
            {
                m_gameObjects.push_back(gameObject);
            }
        }
        m_gameObjectsToAdd.clear();

        // Start all newly added game objects
        // Start() is safe to call multiple times (checks m_started internally)
        for (auto& gameObject : m_gameObjects)
        {
            gameObject->Start();
        }
    }

    void Core::Run()
    {
        if (!m_initialized)
        {
            Initialize();
        }

        if (!m_started)
        {
            Start();
        }

        std::cout << "Starting engine main loop..." << std::endl;

        // Initialize timing - set game start time if not already set
        if (m_gameStartTime == 0.0f)
        {
            m_gameStartTime = SDL_GetTicks() / 1000.0f;
        }
        m_lastFrameTime = 0.0f;  // Relative time starts at 0
        m_currentTime = 0.0f;
        
        // Initialize frame rate capping
        m_performanceFrequency = SDL_GetPerformanceFrequency();
        m_lastFrameCounter = SDL_GetPerformanceCounter();

        // Main engine loop
        while (m_running)
        {
            // Handle mode switching FIRST - this may reset quit flags or switch modes
            // This must happen before checking exit conditions
            HandleModeSwitching();
            
            // Check exit conditions AFTER mode switching (which may have reset flags)
            // Only exit if editor window should close (game window closing returns to editor, not quit)
            if (m_editorMode)
            {
                // In editor mode, exit if editor window should close or quit is requested
                if (m_windowSystem->ShouldClose() || (m_inputManager && m_inputManager->GetQuit()))
                {
                    std::cout << "Editor window closing - exiting application" << std::endl;
                    break;
                }
            }
            else
            {
                // In game mode, we should have already switched back to editor if game window closed
                // This check is a safety net - if we're still in game mode and game window is gone, something went wrong
                if (!m_gameWindowSystem)
                {
                    std::cerr << "Warning: In game mode but game window is null - switching to editor" << std::endl;
                    SwitchToEditorMode();
                    continue;  // Skip to next iteration after switching
                }
                
                // If game window should close, HandleModeSwitching() should have handled it
                // But if quit is still set, it means we need to return to editor
                if (m_gameWindowSystem->ShouldClose() || (m_inputManager && m_inputManager->GetQuit()))
                {
                    // This should have been handled by HandleModeSwitching(), but as a safety net:
                    if (m_gameWindowSystem->ShouldClose())
                    {
                        SwitchToEditorMode();
                        continue;  // Continue loop in editor mode
                    }
                }
            }

            // Calculate delta time
            CalculateDeltaTime();

            // Process window events (for current active window)
            ProcessEvents();

            // Update based on current mode
            if (m_editorMode)
            {
                UpdateEditorMode();
            }
            else
            {
                UpdateGameMode();
            }

            // Render frame
            Draw();

            // Swap buffers for current active window
            if (m_editorMode)
            {
                m_windowSystem->SwapBuffers();
            }
            else if (m_gameWindowSystem)
            {
                m_gameWindowSystem->SwapBuffers();
            }

            // Cap framerate to 60 FPS
            CapFrameRate();
        }

        std::cout << "Engine main loop ended" << std::endl;
    }

    void Core::HandleModeSwitching()
    {
        // Check for editor mode switching (Run button clicked)
        if (m_editorMode && m_editorSystem && m_editorSystem->RequestRunGame())
        {
            // Switch to game mode: create game window
            SwitchToGameMode();
        }

        // Check if we should return to editor mode (game closed)
        if (!m_editorMode)
        {
            // Check if game window should close (either from close button, exit button, or quit request)
            bool shouldClose = false;
            if (m_gameWindowSystem && m_gameWindowSystem->ShouldClose())
            {
                shouldClose = true;
                std::cout << "Game window should close flag is set - returning to editor" << std::endl;
            }
            else if (m_inputManager && m_inputManager->GetQuit())
            {
                // Quit flag set (e.g., from exit button or ESC key)
                // In game mode, this means return to editor, not quit the program
                shouldClose = true;
                std::cout << "Quit requested in game mode - returning to editor" << std::endl;
            }
            
            if (shouldClose)
            {
                // Return to editor mode: destroy game window and restore editor
                SwitchToEditorMode();
            }
        }
    }

    void Core::UpdateEditorMode()
    {
        // In editor mode, update editor system
        if (m_editorSystem)
        {
            m_editorSystem->Update(m_deltaTime);
        }
        
        // Process pending GameObjects (in case scene was just loaded)
        ProcessPendingGameObjects();
        
        // Update scene UI (for UIObject positioning and text updates)
        // This allows UIObjects to update their positions when window resizes
        if (m_activeScene && m_activeScene->IsActive())
        {
            m_activeScene->UpdateUI(m_deltaTime);
            // Also call Update() for UIObject positioning
            m_activeScene->Update(m_deltaTime);
            
            // Note: UI anchors are updated automatically when window resizes (in ProcessEvents)
            // No need to update every frame here
        }
        
        // NOTE: Physics and GameObject updates are NOT called in editor mode
        // The game should only run when explicitly in game mode
    }

    void Core::UpdateGameMode()
    {
        // In game mode, update the active scene normally
        // Process pending GameObjects first
        ProcessPendingGameObjects();
        
        // Update active scene if available
        if (m_activeScene && m_activeScene->IsActive())
        {
            // Always call Update() for UIObject positioning
            // This ensures buttons are positioned correctly even when paused
            m_activeScene->Update(m_deltaTime);
            
            // Skip game logic updates when paused, but always update UI
            if (m_paused)
            {
                // When paused, also call UpdateUI for UI-related updates
                m_activeScene->UpdateUI(m_deltaTime);
            }
            
            // Note: UI anchors are updated automatically when window resizes (in ProcessEvents)
            // No need to update every frame here
        }
        
        // Update physics system (before GameObject updates)
        // Skip physics on first frame after reset (deltaTime might be 0 or invalid)
        if (!m_paused && m_physicsSystem && m_deltaTime > 0.0f)
        {
            m_physicsSystem->Update(m_deltaTime);
        }

        // Update GameObjects in Core's main loop
        if (!m_paused)
        {
            // Update all alive game objects
            for (auto& gameObject : m_gameObjects)
            {
                if (gameObject->IsAlive())
                {
                    gameObject->Update(m_deltaTime);
                }
            }
        }

        // Remove dead game objects
        RemoveDeadGameObjects();
    }

    void Core::Stop()
    {
        // Make Stop() idempotent - safe to call multiple times
        // This is important because RequestExit() sets m_running = false, but Stop() still needs to run
        if (m_stopped)
        {
            return;  // Already stopped, nothing to do
        }

        // Mark as stopped first to prevent re-entry
        m_stopped = true;
        m_running = false;
        
        std::cout << "=======================================" << std::endl;
        std::cout << "    ENGINE - Shutting Down Systems" << std::endl;
        std::cout << "=======================================" << std::endl;
        
        // STEP 1: Stop all audio sources and clear channel references BEFORE shutting down audio system
        // This prevents access violations when AudioSourceComponent::OnDestroy() is called later
        if (m_audioSystem && m_audioSystem->IsInitialized())
        {
            std::cout << "Stopping all audio sources..." << std::endl;
            // Collect all game objects from active scene and legacy storage
            std::vector<GameObjectPtr> allGameObjects;
            if (m_activeScene)
            {
                const auto& sceneGameObjects = m_activeScene->GetGameObjects();
                allGameObjects.insert(allGameObjects.end(), sceneGameObjects.begin(), sceneGameObjects.end());
            }
            // Also include legacy game objects
            allGameObjects.insert(allGameObjects.end(), m_gameObjects.begin(), m_gameObjects.end());
            
            m_audioSystem->StopAllAudio(allGameObjects);
        }
        
        // STEP 2: IMPORTANT: Clear all script instances from components BEFORE unloading DLLs
        // This prevents access violations when components are destroyed after DLLs are unloaded
        std::cout << "Clearing script instances..." << std::endl;
        ClearAllScriptInstances();
        
        // STEP 3: IMPORTANT: Unload script DLLs BEFORE shutting down Engine API
        // This ensures ScriptRegistry is cleared before DLLs are unloaded,
        // preventing access violations when static destructors run
        std::cout << "Unloading script DLLs..." << std::endl;
        ScriptLoader::GetInstance().UnloadAllScriptDLLs();
        
        // STEP 4: Shutdown Engine API
        std::cout << "Shutting down Engine API..." << std::endl;
        ENGINE::Engine::Shutdown();
        
        // STEP 5: Cleanup UIObjects BEFORE scene cleanup (scene cleanup also clears its UIObjects)
        // This prevents double-cleanup and access violations
        std::cout << "Cleaning up UIObjects..." << std::endl;
        if (m_uiSystem)
        {
            m_uiSystem->ClearUIObjects();
        }
        for (auto& uiObject : m_uiObjects)
        {
            if (uiObject)
            {
                uiObject->OnDestroy();
            }
        }
        m_uiObjects.clear();
        m_uiObjectsToAdd.clear();

        // STEP 6: Cleanup all game objects (legacy) BEFORE scene cleanup
        std::cout << "Cleaning up GameObjects..." << std::endl;
        for (auto& gameObject : m_gameObjects)
        {
            if (gameObject)
            {
                gameObject->OnDestroy();
            }
        }
        m_gameObjects.clear();
        m_gameObjectsToAdd.clear();

        // STEP 7: Cleanup active scene AFTER clearing Core's containers
        // Scene cleanup will clear its own UIObjects container, but we've already cleared Core's references
        std::cout << "Cleaning up active scene..." << std::endl;
        if (m_activeScene)
        {
            m_activeScene->Cleanup();
        }
        
        // STEP 8: Cleanup SceneManager (clear scene registry)
        std::cout << "Cleaning up SceneManager..." << std::endl;
        if (m_sceneManager)
        {
            m_sceneManager.reset();
        }
        
        // STEP 9: Cleanup ResourceManager unused fonts (before destroying OpenGL contexts)
        std::cout << "Cleaning up unused resources..." << std::endl;
        auto& resourceManager = ResourceManager::GetInstance();
        resourceManager.CleanupUnusedFonts();
        
        // STEP 10: CRITICAL: Cleanup OpenGL resources BEFORE destroying OpenGL contexts
        // All OpenGL resource cleanup must happen while a valid context is still current
        // Determine which context to use for cleanup (prefer editor window, fallback to game window)
        std::shared_ptr<WindowSystem> cleanupContext = nullptr;
        if (m_windowSystem && m_windowSystem->GetGLContext())
        {
            cleanupContext = m_windowSystem;
        }
        else if (m_gameWindowSystem && m_gameWindowSystem->GetGLContext())
        {
            cleanupContext = m_gameWindowSystem;
        }
        
        if (cleanupContext)
        {
            // Make the context current for cleanup operations
            SDL_GL_MakeCurrent(cleanupContext->GetWindow(), cleanupContext->GetGLContext());
            
            // Cleanup PostProcessingSystem (OpenGL resources: framebuffers, textures, VAOs)
            std::cout << "Cleaning up PostProcessingSystem..." << std::endl;
            if (m_postProcessingSystem && m_postProcessingSystem->IsInitialized())
            {
                m_postProcessingSystem->Cleanup();
            }
            
            // Cleanup UISystem (OpenGL resources: fonts, textures, VAOs)
            std::cout << "Cleaning up UISystem..." << std::endl;
            if (m_uiSystem && m_uiSystem->IsInitialized())
            {
                m_uiSystem->Cleanup();
            }
            
            // Cleanup RenderSystem resources (render textures, shadow maps)
            std::cout << "Cleaning up RenderSystem resources..." << std::endl;
            if (m_renderSystem)
            {
                // Cleanup render texture
                auto renderTexture = m_renderSystem->GetRenderTexture();
                if (renderTexture)
                {
                    renderTexture->Cleanup();
                }
                
                // Cleanup shadow maps (they're managed internally, but we need to ensure they're cleaned up)
                // Shadow maps are cleaned up when SetShadowEnabled(false) is called
                m_renderSystem->SetShadowEnabled(false);
            }
            
            // Unbind any remaining OpenGL state
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            glBindVertexArray(0);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, 0);
            
            // Flush OpenGL commands to ensure cleanup is complete
            glFlush();
            glFinish();
        }
        else
        {
            // No valid context available, but still try to cleanup (may fail silently)
            std::cout << "Warning: No valid OpenGL context for cleanup, attempting cleanup anyway..." << std::endl;
            if (m_postProcessingSystem && m_postProcessingSystem->IsInitialized())
            {
                m_postProcessingSystem->Cleanup();
            }
            if (m_uiSystem && m_uiSystem->IsInitialized())
            {
                m_uiSystem->Cleanup();
            }
            if (m_renderSystem)
            {
                auto renderTexture = m_renderSystem->GetRenderTexture();
                if (renderTexture)
                {
                    renderTexture->Cleanup();
                }
                m_renderSystem->SetShadowEnabled(false);
            }
        }
        
        // STEP 11: Shutdown editor system (ImGui/OpenGL) before destroying OpenGL context
        std::cout << "Shutting down EditorSystem..." << std::endl;
        if (m_editorSystem)
        {
            m_editorSystem->Shutdown();
        }
        
        // STEP 12: Shutdown audio system
        std::cout << "Shutting down AudioSystem..." << std::endl;
        if (m_audioSystem)
        {
            m_audioSystem->Shutdown();
        }
        
        // STEP 13: Destroy game window if it exists (this will destroy its OpenGL context)
        std::cout << "Destroying game window..." << std::endl;
        if (m_gameWindowSystem)
        {
            // Make sure we're not using the game window context anymore
            SDL_GL_MakeCurrent(nullptr, nullptr);
            m_gameWindowSystem.reset();
        }
        
        // STEP 14: Destroy editor window (this will destroy its OpenGL context)
        // The WindowSystem destructor will handle cleanup, but we ensure it's done explicitly
        std::cout << "Destroying editor window..." << std::endl;
        if (m_windowSystem)
        {
            // Make sure we're not using the editor window context anymore
            SDL_GL_MakeCurrent(nullptr, nullptr);
            // WindowSystem destructor will clean up the window and context
            m_windowSystem.reset();
        }
        
        // STEP 15: Shutdown SDL (only once, when engine stops)
        // This must be called AFTER all SDL subsystems (audio, video) are shut down
        std::cout << "Shutting down SDL..." << std::endl;
        SDL_Quit();

        std::cout << "=======================================" << std::endl;
        std::cout << "Engine stopped successfully" << std::endl;
        std::cout << "=======================================" << std::endl;
    }

    void Core::CalculateDeltaTime()
    {
        float absoluteTime = SDL_GetTicks() / 1000.0f;
        
        // Calculate relative time since game start (game time starts at 0)
        float currentTime = absoluteTime - m_gameStartTime;
        
        m_deltaTime = currentTime - m_lastFrameTime;
        m_currentTime = currentTime;
        m_lastFrameTime = currentTime;

        // Cap delta time to avoid spiral of death
        if (m_deltaTime > 0.1f)
        {
            m_deltaTime = 0.1f;
        }
    }

    void Core::CapFrameRate()
    {
        // Get current performance counter
        Uint64 currentCounter = SDL_GetPerformanceCounter();
        
        // Calculate elapsed time since last frame (in seconds)
        double elapsedTime = static_cast<double>(currentCounter - m_lastFrameCounter) / static_cast<double>(m_performanceFrequency);
        
        // Calculate how much time we need to wait to reach target frame time
        double sleepTime = TARGET_FRAME_TIME - elapsedTime;
        
        // Calculate target counter for this frame
        Uint64 targetCounter = m_lastFrameCounter + static_cast<Uint64>(TARGET_FRAME_TIME * static_cast<double>(m_performanceFrequency));
        
        if (sleepTime > 0.0)
        {
            // If we need to sleep more than 1ms, use SDL_Delay for coarse sleeping
            if (sleepTime > 0.001)
            {
                // Sleep for (sleepTime - 0.001) seconds to leave 1ms for busy-wait precision
                SDL_Delay(static_cast<Uint32>((sleepTime - 0.001) * 1000.0));
            }
            
            // Busy-wait for the remaining time for precision (up to 1ms)
            // This ensures we hit exactly 60 FPS
            while (SDL_GetPerformanceCounter() < targetCounter)
            {
                // Busy-wait - this is fine for the last millisecond
                // It ensures precise frame timing
            }
            
            // Use target counter as the reference for next frame to maintain consistent timing
            m_lastFrameCounter = targetCounter;
        }
        else
        {
            // Frame took longer than target time - update counter to current time
            // This prevents accumulating lag
            m_lastFrameCounter = currentCounter;
        }
    }

    void Core::SetupOpenGLContext(std::shared_ptr<WindowSystem> windowSystem)
    {
        if (!windowSystem) return;
        
        // Make the window's context current
        SDL_GL_MakeCurrent(windowSystem->GetWindow(), windowSystem->GetGLContext());
        
        // Reinitialize GLEW for the context (needed when switching contexts)
        glewExperimental = GL_TRUE;
        GLenum glewError = glewInit();
        if (glewError != GLEW_OK)
        {
            std::cerr << "Error reinitializing GLEW: " << glewGetErrorString(glewError) << std::endl;
        }
        
        // Reinitialize OpenGL state for the context
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LESS);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glEnable(GL_CULL_FACE);
        glCullFace(GL_BACK);
        glFrontFace(GL_CCW);
        
        // Set viewport
        glViewport(0, 0, windowSystem->GetWidth(), windowSystem->GetHeight());
    }

    void Core::InvalidateContextSpecificResources()
    {
        // Invalidate all model VAOs so they get recreated in the new context
        // VAOs are context-specific, so even with shared contexts, they need to be recreated
        auto& resourceManager = ResourceManager::GetInstance();
        auto modelPaths = resourceManager.GetAllModelPaths();
        int invalidatedCount = 0;
        for (const auto& path : modelPaths)
        {
            auto model = resourceManager.GetModel(path);
            if (model)
            {
                model->InvalidateVAO();
                invalidatedCount++;
            }
        }
        std::cout << "Invalidated " << invalidatedCount << " model VAOs for new context" << std::endl;
    }

    void Core::SwitchToGameMode()
    {
        std::cout << "Switching to game mode..." << std::endl;
        
        // CRITICAL: Reset game state first to ensure fresh start
        ResetGameState();
        
        // Get the scene file path from editor system
        std::string sceneFilePath;
        if (m_editorSystem)
        {
            sceneFilePath = m_editorSystem->GetCurrentSceneFilePath();
        }
        
        // If no file path, try to get it from EditorScene
        if (sceneFilePath.empty() && m_activeScene)
        {
            auto editorScene = std::dynamic_pointer_cast<EditorScene>(m_activeScene);
            if (editorScene)
            {
                sceneFilePath = editorScene->GetSceneFilePath();
            }
        }
        
        // Stop all audio before clearing GameObjects
        if (m_audioSystem && m_audioSystem->IsInitialized())
        {
            m_audioSystem->StopAllAudio(m_gameObjects);
        }

        // Clear all GameObjects from Core when switching to game mode
        // This ensures complete separation from editor state
        for (auto& gameObject : m_gameObjects)
        {
            gameObject->OnDestroy();
        }
        m_gameObjects.clear();
        m_gameObjectsToAdd.clear();

        // Clear all UIObjects from Core and UISystem when switching to game mode
        if (m_uiSystem)
        {
            m_uiSystem->ClearUIObjects();
        }
        for (auto& uiObject : m_uiObjects)
        {
            if (uiObject)
            {
                uiObject->OnDestroy();
            }
        }
        m_uiObjects.clear();
        m_uiObjectsToAdd.clear();
        
        // Hide editor window
        m_windowSystem->SetVisible(false);
        
        // Set up shared OpenGL context before creating game window
        // This allows OpenGL resources (shaders, textures, VBOs) to be shared between contexts
        SDL_GLContext editorContext = m_windowSystem->GetGLContext();
        if (editorContext)
        {
            // Make editor context current so we can set sharing attribute
            SDL_GL_MakeCurrent(m_windowSystem->GetWindow(), editorContext);
            // Set attribute to share resources with current context
            SDL_GL_SetAttribute(SDL_GL_SHARE_WITH_CURRENT_CONTEXT, 1);
        }
        
        // Create game window (will use shared context)
        m_gameWindowSystem = std::make_shared<WindowSystem>("Game", 1280, 720);
        if (!m_gameWindowSystem->Initialize())
        {
            std::cerr << "Failed to initialize game window!" << std::endl;
            // Return to editor mode on failure
            m_windowSystem->SetVisible(true);
            m_gameWindowSystem.reset();
            return;
        }
        
        // Setup OpenGL context for game window
        SetupOpenGLContext(m_gameWindowSystem);
        
        // If we have a scene file path, load the scene from file (ensures we run with saved state)
        // Otherwise, reload the current scene
        if (!sceneFilePath.empty())
        {
            std::cout << "Loading scene from file for game mode: " << sceneFilePath << std::endl;
            auto gameScene = SceneSerializer::DeserializeScene(sceneFilePath, GetWeakCore());
            if (gameScene)
            {
                SetActiveScene(gameScene);
                // Setup and start the scene
                if (!m_activeScene->IsSetup())
                {
                    m_activeScene->Setup();
                }
                if (m_started)
                {
                    m_activeScene->Start();
                    ProcessPendingGameObjects();
                    LoadUIObjectsFromScene();
                    ProcessPendingUIObjects();
                    
                    // Update UI positions for game window size (scales from editor reference size)
                    // This only updates positions, not the stored anchor reference size
                    if (m_gameWindowSystem)
                    {
                        m_activeScene->UpdateUIAnchors(m_gameWindowSystem->GetWidth(), m_gameWindowSystem->GetHeight());
                    }
                }
                std::cout << "Game mode: Scene loaded from file, GameObjects count: " << m_gameObjects.size() << std::endl;
            }
            else
            {
                std::cerr << "Core::SwitchToGameMode: Failed to load scene from file: " << sceneFilePath << std::endl;
                // Fallback: try to reload current scene
                if (m_activeScene)
                {
                    m_activeScene->Reload();
                }
            }
        }
        else if (m_activeScene)
        {
            // No file path, reload current scene
            std::cout << "No scene file path, reloading current scene" << std::endl;
            m_activeScene->Reload();
            // Start the scene if engine is already started
            if (m_started)
            {
                m_activeScene->Start();
                // Process pending GameObjects after scene setup
                ProcessPendingGameObjects();
                // Note: UIObjects will be loaded after UISystem is initialized below
            }
            std::cout << "Game mode: Scene reloaded, GameObjects count: " << m_gameObjects.size() << std::endl;
            
            // Update UI positions for game window size (scales from editor reference size)
            if (m_gameWindowSystem)
            {
                m_activeScene->UpdateUIAnchors(m_gameWindowSystem->GetWidth(), m_gameWindowSystem->GetHeight());
            }
        }
        else
        {
            std::cerr << "Warning: No active scene when switching to game mode!" << std::endl;
        }
        
        // Find and set the scene's camera as active camera
        // GameObjects are managed by Core, so search in m_gameObjects
        GameObjectPtr sceneCamera = nullptr;
        for (const auto& gameObject : m_gameObjects)
        {
            if (gameObject->IsAlive() && gameObject->HasComponent<CameraComponent>())
            {
                sceneCamera = gameObject;
                m_renderSystem->SetActiveCamera(gameObject);
                std::cout << "Set scene camera as active camera for game mode" << std::endl;
                break;
            }
        }
        if (!sceneCamera)
        {
            std::cerr << "Warning: No camera found in scene for game mode!" << std::endl;
        }
        
        // Recreate render systems for game window context
        // OpenGL resources (framebuffers, textures) need to be recreated in the new context
        int gameWidth = m_gameWindowSystem->GetWidth();
        int gameHeight = m_gameWindowSystem->GetHeight();
        
        // Resize render systems (this will recreate render textures in the new context)
        // ResizeRenderTexture will call RenderTexture::Resize which will recreate it
        m_renderSystem->ResizeRenderTexture(gameWidth, gameHeight);
        
        // Verify render texture is valid
        auto renderTexture = m_renderSystem->GetRenderTexture();
        if (!renderTexture || !renderTexture->IsValid())
        {
            std::cerr << "ERROR: Render texture is invalid after resize!" << std::endl;
        }
        
        // Reinitialize post-processing system for the new context
        if (!m_postProcessingSystem->IsInitialized())
        {
            m_postProcessingSystem->Initialize(gameWidth, gameHeight);
        }
        else
        {
            m_postProcessingSystem->Resize(gameWidth, gameHeight);
            // Reinitialize fullscreen quad to ensure VAOs work in the new context
            m_postProcessingSystem->ReinitializeFullscreenQuad();
        }
        
        std::cout << "Render systems initialized for game window (" << gameWidth << "x" << gameHeight << ")" << std::endl;
        
        // Invalidate context-specific resources (VAOs, etc.)
        InvalidateContextSpecificResources();
        
        // Initialize UI system in game context (fonts/textures will be created in this context)
        // This must happen AFTER the context switch so fonts are created in the game window context
        if (m_uiSystem->IsInitialized())
        {
            // UISystem was initialized in editor context, need to reinitialize for game context
            m_uiSystem->Cleanup();
        }
        m_uiSystem->Initialize(weak_from_this());
        
        // Load UIObjects from scene into UISystem (after UISystem is initialized)
        // This must happen after UISystem is initialized so UIObjects can be added
        LoadUIObjectsFromScene();
        ProcessPendingUIObjects();
        
        // Update UI positions for game window size (scales from editor reference size)
        // This only updates positions, preserving the original editor anchor reference size
        if (m_activeScene && m_gameWindowSystem)
        {
            m_activeScene->UpdateUIAnchors(m_gameWindowSystem->GetWidth(), m_gameWindowSystem->GetHeight());
        }
        
        // Update camera aspect ratio for game window
        if (sceneCamera)
        {
            auto cameraComp = sceneCamera->GetComponent<CameraComponent>();
            if (cameraComp)
            {
                float aspect = static_cast<float>(gameWidth) / static_cast<float>(gameHeight);
                cameraComp->SetAspectRatio(aspect);
            }
        }
        
        // Reset input state to ensure fresh state for game mode
        // This prevents stale mouse/keyboard state from affecting button clicks
        if (m_inputManager)
        {
            m_inputManager->ResetAllState();
        }
        
        // Switch to game mode
        m_editorMode = false;
        if (m_editorSystem)
        {
            m_editorSystem->SetEditorMode(false);
            m_editorSystem->ClearRunGameRequest();  // Clear the request flag
        }
        
        std::cout << "Switched to game mode - Game window created and visible" << std::endl;
    }

    void Core::RequestReturnToEditor()
    {
        // This method can be called from game mode to request returning to editor
        // It sets a flag that will be checked in the main loop
        if (!m_editorMode && m_gameWindowSystem)
        {
            std::cout << "Return to editor requested from game mode" << std::endl;
            m_gameWindowSystem->SetShouldClose(true);
        }
    }

    void Core::RequestExit()
    {
        // Request to exit the application
        // This sets m_running = false, which will cause the main loop to exit naturally
        // after the current frame completes. This allows ImGui to finish rendering
        // before shutdown occurs, preventing access violations.
        if (m_running)
        {
            std::cout << "Exit requested - will exit after current frame completes" << std::endl;
            m_running = false;
        }
    }

    void Core::ResetGameState()
    {
        // Reset all game-specific state to ensure fresh start each time
        m_paused = false;
        // Reset timing to start fresh - game time will start from 0
        float currentSDLTime = SDL_GetTicks() / 1000.0f;
        m_gameStartTime = currentSDLTime;  // Store when this game run starts
        m_lastFrameTime = 0.0f;  // Relative time starts at 0
        m_currentTime = 0.0f;    // Game time starts at 0
        m_deltaTime = 0.0f;
        // Reset frame rate capping counter for consistent timing
        m_lastFrameCounter = SDL_GetPerformanceCounter();
        std::cout << "Game state reset - time will start from 0" << std::endl;
    }

    void Core::RestartActiveScene()
    {
        // Restart the active scene from scratch
        if (m_activeScene)
        {
            std::cout << "Restarting active scene..." << std::endl;
            m_activeScene->Restart();
            std::cout << "Scene restarted successfully" << std::endl;
        }
        else
        {
            std::cerr << "Warning: No active scene to restart" << std::endl;
        }
    }

    void Core::ReloadActiveScene()
    {
        // Reload the active scene to restore original GameObject state
        // This is used when returning to editor mode to restore original transforms
        if (m_activeScene)
        {
            std::cout << "Reloading active scene to restore original state..." << std::endl;
            
            // Stop all audio before reloading scene
            if (m_audioSystem && m_audioSystem->IsInitialized())
            {
                m_audioSystem->StopAllAudio(m_gameObjects);
            }
            
            m_activeScene->Reload();
            // Start the scene if engine is already started
            if (m_started)
            {
                m_activeScene->Start();
            }
            std::cout << "Scene reloaded successfully" << std::endl;
        }
        else
        {
            std::cerr << "Warning: No active scene to reload" << std::endl;
        }
    }

    void Core::SwitchToEditorMode()
    {
        std::cout << "Switching back to editor mode..." << std::endl;
        
        // CRITICAL: Reset quit flag FIRST to prevent main loop from exiting
        // This must happen before any cleanup that might trigger events
        if (m_inputManager)
        {
            m_inputManager->SetQuit(false);
        }
        
        // Clear UIObjects before cleanup to ensure fresh state on next game run
        if (m_uiSystem && m_uiSystem->IsInitialized())
        {
            m_uiSystem->ClearUIObjects();
        }
        
        // Clear UIObjects from Core
        for (auto& uiObject : m_uiObjects)
        {
            if (uiObject)
            {
                uiObject->OnDestroy();
            }
        }
        m_uiObjects.clear();
        m_uiObjectsToAdd.clear();
        
        // Clean up UI system resources created in game context
        // This ensures fonts and textures are properly cleaned up
        if (m_uiSystem && m_uiSystem->IsInitialized())
        {
            std::cout << "Cleaning up UISystem before switching contexts..." << std::endl;
            m_uiSystem->Cleanup();
        }
        
        // Stop all audio before clearing GameObjects
        if (m_audioSystem && m_audioSystem->IsInitialized())
        {
            m_audioSystem->StopAllAudio(m_gameObjects);
        }

        // Clear all GameObjects from Core when returning to editor mode
        // This ensures clean state for editor preview
        for (auto& gameObject : m_gameObjects)
        {
            gameObject->OnDestroy();
        }
        m_gameObjects.clear();
        m_gameObjectsToAdd.clear();
        
        // Destroy game window and its context FIRST
        // This ensures proper separation and prevents any lingering game window events
        if (m_gameWindowSystem)
        {
            // CRITICAL: Cleanup context-specific OpenGL resources before destroying the context
            // This prevents memory leaks when the context is destroyed
            // Post-processing system resources (framebuffers, textures) are context-specific
            // We need to make the game context current to cleanup resources properly
            if (m_postProcessingSystem && m_postProcessingSystem->IsInitialized())
            {
                std::cout << "Cleaning up PostProcessingSystem resources before destroying game context..." << std::endl;
                // Make game context current to cleanup OpenGL resources
                SDL_GL_MakeCurrent(m_gameWindowSystem->GetWindow(), m_gameWindowSystem->GetGLContext());
                m_postProcessingSystem->Cleanup();
            }
            
            // Now make sure we're not using the game window context anymore
            SDL_GL_MakeCurrent(nullptr, nullptr);
            
            // Reset the should close flag before destroying
            m_gameWindowSystem->SetShouldClose(false);
            
            // Destroy the game window (this will also destroy its OpenGL context)
            m_gameWindowSystem.reset();
            std::cout << "Game window destroyed and context released" << std::endl;
        }
        
        // Setup OpenGL context for editor window (uses helper method)
        // This must happen after game window is destroyed
        SetupOpenGLContext(m_windowSystem);
        
        int editorWidth = m_windowSystem->GetWidth();
        int editorHeight = m_windowSystem->GetHeight();
        
        // Force EditorSystem to reset its scene view size tracking
        // This will cause it to resize the render texture to match the scene view on the next frame
        if (m_editorSystem)
        {
            m_editorSystem->ResetSceneViewSize();
        }
        
        // Ensure render texture exists with a valid size
        // EditorSystem will resize it to match the actual scene view panel size on the next frame
        // But we need a valid render texture to start with
        auto renderTexture = m_renderSystem->GetRenderTexture();
        if (!renderTexture || !renderTexture->IsValid())
        {
            // Create render texture with a reasonable default size
            // EditorSystem will resize it to match the scene view on the next frame
            int defaultSceneViewWidth = 800;
            int defaultSceneViewHeight = 600;
            m_renderSystem->ResizeRenderTexture(defaultSceneViewWidth, defaultSceneViewHeight);
            // Don't resize post-processing system here - it will be resized when post-processing preview is enabled
            // This avoids unnecessary texture recreations when preview is disabled
            std::cout << "Created default render texture (" << defaultSceneViewWidth << "x" << defaultSceneViewHeight << ") - will be resized by EditorSystem" << std::endl;
        }
        
        // Reinitialize post-processing system's fullscreen quad for editor context
        // VAOs need to be recreated in the editor context
        if (m_postProcessingSystem->IsInitialized())
        {
            m_postProcessingSystem->ReinitializeFullscreenQuad();
        }
        
        // Invalidate context-specific resources (VAOs, etc.) - uses helper method
        InvalidateContextSpecificResources();
        
        // Verify render texture is valid
        if (!renderTexture || !renderTexture->IsValid())
        {
            std::cerr << "ERROR: Render texture is invalid after resize!" << std::endl;
        }
        
        // CRITICAL: Reload the scene to restore original GameObject state (transforms, etc.)
        // This ensures the editor shows the scene in its original state, not the modified game state
        // Ensure GameObjects are cleared before Reload() (safety check)
        if (!m_gameObjects.empty() || !m_gameObjectsToAdd.empty())
        {
            std::cout << "Warning: GameObjects not fully cleared before Reload() in SwitchToEditorMode()" << std::endl;
            for (auto& gameObject : m_gameObjects)
            {
                gameObject->OnDestroy();
            }
            m_gameObjects.clear();
            m_gameObjectsToAdd.clear();
        }
        
        // Reinitialize UISystem for editor context (if not already initialized or if it was cleaned up)
        if (!m_uiSystem->IsInitialized())
        {
            m_uiSystem->Initialize(weak_from_this());
        }
        
        // Reload() will cleanup and re-setup the scene, recreating all GameObjects and UIObjects
        if (m_activeScene)
        {
            m_activeScene->Reload();
            // Start the scene if engine is already started (for preview)
            if (m_started)
            {
                m_activeScene->Start();
                // Process pending GameObjects after scene setup
                ProcessPendingGameObjects();
                // Load UIObjects from scene into UISystem
                LoadUIObjectsFromScene();
                // Process pending UIObjects
                ProcessPendingUIObjects();
                
                // Restore UI positions to editor viewport size after reload
                // This restores positions from the original anchor reference size (editor viewport)
                // The scene was loaded with reference size, so we just need to update positions
                if (m_editorSystem)
                {
                    int viewportWidth, viewportHeight;
                    m_editorSystem->GetSceneViewSize(viewportWidth, viewportHeight);
                    if (viewportWidth > 0 && viewportHeight > 0)
                    {
                        m_activeScene->UpdateUIAnchors(viewportWidth, viewportHeight);
                    }
                    else if (m_windowSystem)
                    {
                        // Fallback to window size if viewport size not available yet
                        m_activeScene->UpdateUIAnchors(m_windowSystem->GetWidth(), m_windowSystem->GetHeight());
                    }
                }
                else if (m_windowSystem)
                {
                    // Fallback if editor system not available
                    m_activeScene->UpdateUIAnchors(m_windowSystem->GetWidth(), m_windowSystem->GetHeight());
                }
            }
            std::cout << "Editor mode: Scene reloaded, GameObjects count: " << m_gameObjects.size() << ", UIObjects count: " << m_uiObjects.size() << std::endl;
        }
        else
        {
            std::cerr << "Warning: No active scene when switching to editor mode!" << std::endl;
        }
        
        // Show editor window and ensure it's visible and focused
        m_windowSystem->SetVisible(true);
        
        // Clear editor selections when returning from game mode
        if (m_editorSystem)
        {
            m_editorSystem->SetSelectedGameObject(nullptr);
            m_editorSystem->SetSelectedUIObject(nullptr);
        }
        
        // Switch back to editor mode
        m_editorMode = true;
        if (m_editorSystem)
        {
            m_editorSystem->SetEditorMode(true);
        }
        
        // Reset all input state to clear any stale mouse/keyboard state
        // This ensures clean input state when returning to editor
        if (m_inputManager)
        {
            m_inputManager->ResetAllState();
        }
        
        // CRITICAL: Ensure we keep running in editor mode
        // The main loop should continue, not exit
        m_running = true;
        
        std::cout << "Returned to editor mode - Editor window restored and visible, scene reloaded" << std::endl;
    }

    void Core::ProcessEvents()
    {
        // Determine which window system to use based on mode
        std::shared_ptr<WindowSystem> activeWindow = m_editorMode ? m_windowSystem : m_gameWindowSystem;
        if (!activeWindow) return;

        // Store previous window size
        static int prevWidth = activeWindow->GetWidth();
        static int prevHeight = activeWindow->GetHeight();

        // Reset InputManager per-frame states
        if (m_inputManager)
        {
            m_inputManager->ResetFrameState();
        }

        // Process SDL events
        // In editor mode, we need to pass events to ImGui first, then to InputManager
        // In game mode, just process events normally
        SDL_Event event;
        while (SDL_PollEvent(&event))
        {
            if (m_editorMode && m_editorSystem)
            {
                // In editor mode, pass events to ImGui first
                // ImGui_ImplSDL2_ProcessEvent will return true if ImGui wants to capture the event
                bool imguiHandled = ImGui_ImplSDL2_ProcessEvent(&event);
                
                // Always process mouse motion events when relative mouse mode is active
                // This ensures camera rotation continues even when mouse reaches window edge
                // SDL_SetRelativeMouseMode should warp the mouse, but we need to process all motion events
                bool isRelativeMouseMode = SDL_GetRelativeMouseMode() == SDL_TRUE;
                bool shouldAlwaysProcess = (event.type == SDL_MOUSEMOTION && isRelativeMouseMode) ||
                                          event.type == SDL_WINDOWEVENT || 
                                          event.type == SDL_QUIT;
                
                // Always process window events, quit events, and mouse motion when locked
                // For other events, only process if ImGui didn't handle them
                if (!imguiHandled || shouldAlwaysProcess)
                {
                    // Process in InputManager for non-ImGui input (like camera controls)
                    if (m_inputManager)
                    {
                        m_inputManager->ProcessEvent(event);
                    }
                }
            }
            else
            {
                // In game mode, check for window close events specifically for the game window
                if (event.type == SDL_WINDOWEVENT)
                {
                    if (event.window.event == SDL_WINDOWEVENT_CLOSE)
                    {
                        // Check if this close event is for the game window
                        if (m_gameWindowSystem && event.window.windowID == SDL_GetWindowID(m_gameWindowSystem->GetWindow()))
                        {
                            std::cout << "Game window close button clicked - returning to editor" << std::endl;
                            // Set the window's should close flag
                            m_gameWindowSystem->SetShouldClose(true);
                            // Don't process this event in InputManager - we handle it ourselves
                            // This prevents SDL_QUIT from being triggered and InputManager from setting quit flag
                            continue;  // Skip processing this event in InputManager
                        }
                    }
                }
                
                // Don't process SDL_QUIT in game mode - we handle window closing ourselves
                // SDL_QUIT should only quit the entire application when editor window closes
                if (event.type == SDL_QUIT)
                {
                    // In game mode, SDL_QUIT might be triggered by the game window closing
                    // We want to ignore it and handle it via SDL_WINDOWEVENT_CLOSE instead
                    // This allows us to return to editor mode instead of quitting the application
                    std::cout << "SDL_QUIT received in game mode - ignoring (handled via window close event)" << std::endl;
                    continue;  // Skip processing SDL_QUIT in game mode
                }
                
                // Process other events normally through InputManager
                if (m_inputManager)
                {
                    m_inputManager->ProcessEvent(event);
                }
            }
        }

        // Then handle window events (resize, close, etc.)
        // WindowSystem checks window state directly
        activeWindow->HandleEvents();

        // Check if window was resized
        int currentWidth = activeWindow->GetWidth();
        int currentHeight = activeWindow->GetHeight();
        
        if (currentWidth != prevWidth || currentHeight != prevHeight)
        {
            // In editor mode, render textures are managed by EditorSystem (scene view size)
            // In game mode, resize render textures to window size
            if (!m_editorMode)
            {
                // Resize render textures to window size (game mode)
                m_renderSystem->ResizeRenderTexture(currentWidth, currentHeight);
                m_postProcessingSystem->Resize(currentWidth, currentHeight);
            }
            // In editor mode, EditorSystem will handle resizing render textures to scene view size
            // We don't resize here to avoid unnecessary recreations
            
            // Update UI anchors for all scenes when window resizes
            if (m_activeScene)
            {
                if (m_editorMode && m_editorSystem)
                {
                    // In editor mode, use viewport size (where UI is actually rendered)
                    int viewportWidth, viewportHeight;
                    m_editorSystem->GetSceneViewSize(viewportWidth, viewportHeight);
                    if (viewportWidth > 0 && viewportHeight > 0)
                    {
                        m_activeScene->UpdateUIAnchors(viewportWidth, viewportHeight);
                    }
                    else
                    {
                        // Fallback to window size if viewport size not available yet
                        m_activeScene->UpdateUIAnchors(currentWidth, currentHeight);
                    }
                }
                else
                {
                    // In game mode, use the actual window size
                    m_activeScene->UpdateUIAnchors(currentWidth, currentHeight);
                }
            }
            
            prevWidth = currentWidth;
            prevHeight = currentHeight;
        }
    }

    void Core::Update(float deltaTime)
    {
        if (!m_running) return;

        // Update logic is now handled by UpdateEditorMode() and UpdateGameMode()
        // This method is kept for backwards compatibility but delegates to mode-specific methods
        if (m_editorMode)
        {
            UpdateEditorMode();
        }
        else
        {
            UpdateGameMode();
        }
    }

    void Core::Draw()
    {
        if (!m_running) return;

        // Update lighting system before rendering
        if (m_lightingSystem && m_activeScene)
        {
            const auto& gameObjects = m_activeScene->GetGameObjects();
            m_lightingSystem->Update(gameObjects);
        }

        // Update audio system
        if (m_audioSystem && m_audioSystem->IsInitialized() && m_activeScene)
        {
            const auto& gameObjects = m_activeScene->GetGameObjects();
            m_audioSystem->Update(gameObjects);
        }

        // Determine which window system to use based on mode
        std::shared_ptr<WindowSystem> activeWindow = m_editorMode ? m_windowSystem : m_gameWindowSystem;
        if (!activeWindow) return;

        if (m_editorMode && m_editorSystem)
        {
            // Editor mode: Render scene with editor camera
            // CRITICAL: Ensure we're using the editor window's OpenGL context
            SDL_GL_MakeCurrent(m_windowSystem->GetWindow(), m_windowSystem->GetGLContext());
            
            // Step 1: Begin scene rendering to render texture
            // The render texture size should match the scene view size (set by EditorSystem)
            m_renderSystem->BeginSceneRender(m_activeScene);
            
            // IMPORTANT: Clear active camera so UpdateCameraMatrices() doesn't overwrite our editor camera
            // The editor camera is not a GameObject, so we need to set matrices directly
            m_renderSystem->SetActiveCamera(nullptr);
            
            // Set editor camera for rendering
            auto editorCamera = m_editorSystem->GetEditorCamera();
            if (editorCamera)
            {
                // Get fresh matrices each frame (camera may have been updated)
                glm::mat4 viewMatrix = editorCamera->GetViewMatrix();
                glm::mat4 projMatrix = editorCamera->GetProjectionMatrix();
                
                // Set editor camera matrices in render system
                // These will be used because m_activeCamera is null
                m_renderSystem->SetViewMatrix(viewMatrix);
                m_renderSystem->SetProjectionMatrix(projMatrix);
            }
            else
            {
                std::cerr << "WARNING: Editor camera is null in editor mode rendering!" << std::endl;
                // Use default matrices if editor camera is not available
                glm::mat4 defaultView = glm::lookAt(
                    glm::vec3(0.0f, 0.0f, 10.0f),
                    glm::vec3(0.0f, 0.0f, 0.0f),
                    glm::vec3(0.0f, 1.0f, 0.0f)
                );
                glm::mat4 defaultProj = glm::perspective(45.0f, 16.0f / 9.0f, 0.1f, 100.0f);
                m_renderSystem->SetViewMatrix(defaultView);
                m_renderSystem->SetProjectionMatrix(defaultProj);
            }
            
            // Step 2: Draw all game objects to render texture
            // The m_useManualMatrices flag (set by SetViewMatrix/SetProjectionMatrix) will
            // prevent UpdateCameraMatrices() from overwriting our editor camera matrices
            // even if DrawEntities() finds a camera GameObject
            // GameObjects are managed by Core, so use m_gameObjects directly
            m_renderSystem->DrawEntities(m_gameObjects);
            
            // Step 3: End scene rendering
            m_renderSystem->EndSceneRender();

            // Step 3.5: Apply post-processing preview if enabled
            if (m_editorSystem->IsViewPostProcessingEnabled() && m_postProcessingSystem && m_postProcessingSystem->IsEnabled())
            {
                // Get scene view dimensions
                int sceneViewWidth, sceneViewHeight;
                m_editorSystem->GetSceneViewSize(sceneViewWidth, sceneViewHeight);
                
                if (sceneViewWidth > 0 && sceneViewHeight > 0)
                {
                    // Get or create post-processed render texture
                    auto postProcessedTexture = m_editorSystem->GetPostProcessedTexture();
                    
                    // Check if we need to create or resize
                    bool needsCreate = !postProcessedTexture || !postProcessedTexture->IsValid();
                    bool needsResize = !needsCreate && 
                                     (postProcessedTexture->GetWidth() != sceneViewWidth ||
                                      postProcessedTexture->GetHeight() != sceneViewHeight);
                    
                    if (needsCreate)
                    {
                        // Create new render texture
                        postProcessedTexture = std::make_shared<RenderTexture>();
                        if (!postProcessedTexture->Create(sceneViewWidth, sceneViewHeight))
                        {
                            std::cerr << "Core: Failed to create post-processed render texture!" << std::endl;
                        }
                        // Store it back in EditorSystem
                        m_editorSystem->SetPostProcessedTexture(postProcessedTexture);
                    }
                    else if (needsResize)
                    {
                        // Resize existing render texture (only when dimensions actually change)
                        postProcessedTexture->Resize(sceneViewWidth, sceneViewHeight);
                    }
                    // If neither create nor resize is needed, texture is already correct size
                    
                    // Resize post-processing system to match scene view dimensions
                    // Resize() now checks internally if dimensions changed, so this is safe to call
                    if (m_postProcessingSystem->IsInitialized())
                    {
                        m_postProcessingSystem->Resize(sceneViewWidth, sceneViewHeight);
                    }
                    else
                    {
                        m_postProcessingSystem->Initialize(sceneViewWidth, sceneViewHeight);
                    }
                    
                    // Apply post-processing to the post-processed texture
                    auto renderTexture = m_renderSystem->GetRenderTexture();
                    if (renderTexture && renderTexture->IsValid() && postProcessedTexture && postProcessedTexture->IsValid())
                    {
                        auto colorTexture = renderTexture->GetColorTexture();
                        if (colorTexture && colorTexture->id() != 0)
                        {
                            m_postProcessingSystem->ApplyBloom(colorTexture, postProcessedTexture);
                        }
                    }
                }
            }

            // Step 4: Clear default framebuffer and render editor UI
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            glViewport(0, 0, activeWindow->GetWidth(), activeWindow->GetHeight());
            activeWindow->Clear(0.2f, 0.2f, 0.2f, 1.0f);

            // Render editor UI (which will display the scene texture in the scene view)
            m_editorSystem->Render();
        }
        else
        {
            // Game mode: Normal rendering
            // CRITICAL: Ensure we're using the game window's OpenGL context
            if (m_gameWindowSystem)
            {
                SDL_GL_MakeCurrent(m_gameWindowSystem->GetWindow(), m_gameWindowSystem->GetGLContext());
            }
            
            // Step 1: Begin scene rendering to render texture
            m_renderSystem->BeginSceneRender(m_activeScene);
            
            // Verify camera is set and update its matrices
            auto activeCamera = m_renderSystem->GetActiveCamera();
            if (!activeCamera)
            {
                std::cerr << "WARNING: No active camera in game mode rendering!" << std::endl;
            }
            else
            {
                // Force camera matrix update before rendering
                // This ensures the camera matrices are current
                m_renderSystem->UpdateCameraMatrices();
            }
            
            // Step 2: Draw all game objects to render texture
            // GameObjects are managed by Core, so use m_gameObjects directly
            m_renderSystem->DrawEntities(m_gameObjects);
            
            // Step 3: End scene rendering
            m_renderSystem->EndSceneRender();
        
        // CRITICAL: Ensure game window context is current before post-processing
        if (m_gameWindowSystem)
        {
            SDL_GL_MakeCurrent(m_gameWindowSystem->GetWindow(), m_gameWindowSystem->GetGLContext());
        }
        
        auto renderTexture = m_renderSystem->GetRenderTexture();
        if (renderTexture && renderTexture->IsValid())
        {
            // Bind default framebuffer for post-processing output
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            glViewport(0, 0, activeWindow->GetWidth(), activeWindow->GetHeight());
            
            // Clear default framebuffer with dark color
            activeWindow->Clear(0.0f, 0.0f, 0.0f, 1.0f);
            
            // Apply bloom post-processing (if initialized)
            // This will apply bloom if enabled, or just render the scene texture if disabled
            if (m_postProcessingSystem)
            {
                auto colorTexture = renderTexture->GetColorTexture();
                if (colorTexture && colorTexture->id() != 0)
                {
                    // Apply post-processing
                    m_postProcessingSystem->ApplyBloom(colorTexture);
                }
                else
                {
                    std::cerr << "ERROR: Render texture color texture is invalid! Texture ID: " << (colorTexture ? colorTexture->id() : 0) << std::endl;
                    // Fallback: clear with error color
                    activeWindow->Clear(1.0f, 0.0f, 0.0f, 1.0f);  // Red error color
                }
            }
            else
            {
                std::cerr << "ERROR: Post-processing system not available!" << std::endl;
                // Fallback: Try to render texture directly using a simple approach
                // This is a last resort if post-processing isn't available
                auto colorTexture = renderTexture->GetColorTexture();
                if (colorTexture && colorTexture->id() != 0)
                {
                    // Try to render the texture directly using OpenGL
                    // This is a fallback if post-processing shader isn't available
                    glDisable(GL_DEPTH_TEST);
                    glActiveTexture(GL_TEXTURE0);
                    glBindTexture(GL_TEXTURE_2D, colorTexture->id());
                    
                    // Use a simple shader or fixed-function rendering
                    // For now, just show error color
                    activeWindow->Clear(0.0f, 1.0f, 0.0f, 1.0f);  // Green error color
                    glEnable(GL_DEPTH_TEST);
                }
                else
                {
                    activeWindow->Clear(0.0f, 1.0f, 0.0f, 1.0f);  // Green error color
                }
            }
        }
        else
        {
            std::cerr << "ERROR: Render texture is invalid in game mode! Cannot render scene." << std::endl;
            // Fallback: clear with error color to show something is wrong
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            glViewport(0, 0, activeWindow->GetWidth(), activeWindow->GetHeight());
            activeWindow->Clear(1.0f, 0.0f, 1.0f, 1.0f);  // Magenta error color
        }

            // Step 5: Update UI (handle input) - only if UISystem is initialized
            if (m_uiSystem && m_uiSystem->IsInitialized() && m_inputManager)
            {
                m_uiSystem->Update(m_inputManager, activeWindow->GetWidth(), activeWindow->GetHeight());
            }

            // Step 6: Render UI on top - only if UISystem is initialized
            if (m_uiSystem && m_uiSystem->IsInitialized())
            {
                m_uiSystem->BeginRender();
                m_uiSystem->Render(activeWindow->GetWidth(), activeWindow->GetHeight());
                m_uiSystem->EndRender();
            }
        }
    }

    GameObjectPtr Core::CreateGameObject()
    {
        // Generate unique name based on existing GameObjects
        std::string uniqueName = "GameObject";
        int count = 0;
        std::string candidateName = uniqueName + "_0";
        
        // Find the first available name
        while (true)
        {
            bool nameExists = false;
            for (const auto& existing : m_gameObjects)
            {
                if (existing && existing->IsAlive() && existing->GetName() == candidateName)
                {
                    nameExists = true;
                    break;
                }
            }
            
            if (!nameExists)
            {
                break;
            }
            
            count++;
            candidateName = uniqueName + "_" + std::to_string(count);
        }
        
        // Create GameObject and add it to Core
        auto gameObject = std::make_shared<GameObject>(weak_from_this(), candidateName);
        AddGameObject(gameObject);
        return gameObject;
    }

    void Core::AddGameObject(GameObjectPtr gameObject)
    {
        // Add GameObject to Core's pending list
        // It will be moved to m_gameObjects and started in ProcessPendingGameObjects()
        m_gameObjectsToAdd.push_back(gameObject);
    }

    void Core::RemoveGameObject(GameObjectPtr gameObject)
    {
        // Mark GameObject as dead - it will be removed in RemoveDeadGameObjects()
        gameObject->Kill();
    }

    void Core::RemoveDeadGameObjects()
    {
        // Clean up dead children from parent's children lists
        for (auto& gameObject : m_gameObjects)
        {
            if (gameObject && gameObject->IsAlive())
            {
                const auto& children = gameObject->GetChildren();
                for (const auto& child : children)
                {
                    if (!child || !child->IsAlive())
                    {
                        gameObject->RemoveChild(child);
                    }
                }
            }
        }
        
        // Remove dead GameObjects from storage
        m_gameObjects.erase(
            std::remove_if(m_gameObjects.begin(), m_gameObjects.end(),
                [](const GameObjectPtr& go) { return !go->IsAlive(); }),
            m_gameObjects.end()
        );
    }

    const std::vector<GameObjectPtr>& Core::GetGameObjects() const
    {
        // Return Core's GameObjects (scenes add GameObjects to Core)
        return m_gameObjects;
    }

    UIObjectPtr Core::CreateUIObject()
    {
        // Generate unique name based on existing UIObjects
        std::string uniqueName = "UIObject";
        int count = 0;
        std::string candidateName = uniqueName + "_0";
        
        // Find the first available name
        while (true)
        {
            bool nameExists = false;
            for (const auto& existing : m_uiObjects)
            {
                if (existing && existing->IsAlive() && existing->GetName() == candidateName)
                {
                    nameExists = true;
                    break;
                }
            }
            
            if (!nameExists)
            {
                break;
            }
            
            count++;
            candidateName = uniqueName + "_" + std::to_string(count);
        }
        
        // Create UIObject and add it to Core
        auto uiObject = std::make_shared<UIObject>(weak_from_this(), candidateName);
        AddUIObject(uiObject);
        return uiObject;
    }

    void Core::AddUIObject(UIObjectPtr uiObject)
    {
        // Add UIObject to Core's pending list
        // It will be moved to m_uiObjects and started in ProcessPendingUIObjects()
        m_uiObjectsToAdd.push_back(uiObject);
    }

    void Core::RemoveUIObject(UIObjectPtr uiObject)
    {
        // Mark UIObject as dead - it will be removed in RemoveDeadUIObjects()
        if (uiObject)
        {
            uiObject->Kill();
        }
    }

    void Core::RemoveDeadUIObjects()
    {
        // Remove dead UIObjects from Core's storage
        m_uiObjects.erase(
            std::remove_if(m_uiObjects.begin(), m_uiObjects.end(),
                [](const UIObjectPtr& uiObject) {
                    return !uiObject || !uiObject->IsAlive();
                }),
            m_uiObjects.end()
        );
    }

    const std::vector<UIObjectPtr>& Core::GetUIObjects() const
    {
        // Return Core's UIObjects (loaded from Scene into UISystem)
        return m_uiObjects;
    }

    void Core::ProcessPendingUIObjects()
    {
        // Move UIObjects from m_uiObjectsToAdd to m_uiObjects
        // Check for duplicates to prevent adding the same UIObject twice
        for (auto& uiObject : m_uiObjectsToAdd)
        {
            // Check if this UIObject is already in m_uiObjects
            bool alreadyExists = false;
            for (const auto& existing : m_uiObjects)
            {
                if (existing.get() == uiObject.get())
                {
                    alreadyExists = true;
                    std::cout << "Warning: Attempted to add duplicate UIObject to Core" << std::endl;
                    break;
                }
            }
            
            if (!alreadyExists)
            {
                m_uiObjects.push_back(uiObject);
            }
        }
        m_uiObjectsToAdd.clear();

        // Start all newly added UI objects
        // Start() is safe to call multiple times (checks m_started internally)
        for (auto& uiObject : m_uiObjects)
        {
            if (uiObject)
            {
                uiObject->Start();
            }
        }
    }

    void Core::LoadUIObjectsFromScene()
    {
        if (!m_activeScene || !m_uiSystem)
        {
            return;
        }

        const auto& sceneUIObjects = m_activeScene->GetUIObjects();

        // Clear existing UIObjects from UISystem
        m_uiSystem->ClearUIObjects();
        
        // Clear existing UIObjects from Core (to avoid duplicates when reloading)
        m_uiObjects.clear();
        m_uiObjectsToAdd.clear();

        // Add UIObjects to Core and UISystem
        for (auto& uiObject : sceneUIObjects)
        {
            if (uiObject && uiObject->IsAlive())
            {
                // Check for duplicates in Core's UIObjects before adding
                bool alreadyInCore = false;
                for (const auto& existing : m_uiObjects)
                {
                    if (existing.get() == uiObject.get())
                    {
                        alreadyInCore = true;
                        std::cerr << "WARNING: UIObject '" << uiObject->GetName() << "' already in Core's list!" << std::endl;
                        break;
                    }
                }
                
                if (!alreadyInCore)
                {
                    m_uiObjects.push_back(uiObject);
                }
                
                // Add to UISystem (for rendering/updating) - AddUIObject checks for duplicates
                m_uiSystem->AddUIObject(uiObject);
            }
        }
    }

    void Core::SetActiveScene(ScenePtr scene)
    {
        // Stop all audio before clearing GameObjects when switching scenes
        if (m_audioSystem && m_audioSystem->IsInitialized())
        {
            m_audioSystem->StopAllAudio(m_gameObjects);
        }

        // Clear all GameObjects from Core when switching scenes
        // This ensures clean state for the new scene
        for (auto& gameObject : m_gameObjects)
        {
            gameObject->OnDestroy();
        }
        m_gameObjects.clear();
        m_gameObjectsToAdd.clear();

        // Clear all UIObjects from Core and UISystem when switching scenes
        if (m_uiSystem)
        {
            m_uiSystem->ClearUIObjects();
        }
        for (auto& uiObject : m_uiObjects)
        {
            if (uiObject)
            {
                uiObject->OnDestroy();
            }
        }
        m_uiObjects.clear();
        m_uiObjectsToAdd.clear();

        // Cleanup previous scene if it exists
        if (m_activeScene)
        {
            m_activeScene->Cleanup();
        }

        m_activeScene = scene;
        if (m_activeScene)
        {
            m_activeScene->SetActive(true);
            
            // Setup the scene only if resources are already loaded (engine initialized)
            // Otherwise, Setup() will be called in Start() after initialization
            // Setup() will create GameObjects and add them to Core via AddGameObject()
            // Setup() will also create UIObjects in the scene
            if (m_initialized)
            {
                m_activeScene->Setup();  // Setup the scene
            }
            
            // Start the scene if engine is already started
            // This will process m_gameObjectsToAdd and move them to m_gameObjects
            if (m_started)
            {
                m_activeScene->Start();
                // Process pending GameObjects after scene setup
                ProcessPendingGameObjects();
                // Load UIObjects from scene into UISystem
                LoadUIObjectsFromScene();
                // Process pending UIObjects
                ProcessPendingUIObjects();
            }
        }
    }

    void Core::ClearAllScriptInstances()
    {
        // Clear script instances from all GameObjects
        for (auto& gameObject : m_gameObjects)
        {
            if (gameObject)
            {
                auto scriptComponent = gameObject->GetComponent<ScriptComponent>();
                if (scriptComponent)
                {
                    // Clear the script instance without calling OnDestroy
                    // (the DLL may already be unloaded)
                    scriptComponent->ClearScriptInstance();
                }
            }
        }

        // Clear script instances from all UIObjects
        for (auto& uiObject : m_uiObjects)
        {
            if (uiObject)
            {
                // Clear script instances from UIButtonComponents
                auto buttonComponent = uiObject->GetComponent<UIButtonComponent>();
                if (buttonComponent)
                {
                    buttonComponent->ClearScriptInstance();
                }
            }
        }
    }
}