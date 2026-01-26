#include "Core.h"
#include "GameObject.h"
#include "UIObject.h"
#include "Scene.h"
#include "SceneManager.h"
#include "LoadedScene.h"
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
        m_windowSystem = std::make_shared<WindowSystem>(windowTitle, width, height);
        m_renderSystem = std::make_shared<RenderSystem>();
        m_postProcessingSystem = std::make_shared<PostProcessingSystem>();
        m_uiSystem = std::make_shared<UISystem>();
        m_inputManager = std::make_shared<InputManager>();
        m_physicsSystem = std::make_shared<PhysicsSystem>();
        m_lightingSystem = std::make_shared<LightingSystem>();
        m_audioSystem = std::make_shared<AudioSystem>();
    }

    Core::~Core()
    {
        if (m_running)
        {
            Stop();
        }
        
        if (m_editorSystem)
        {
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

        ENGINE::API::Initialize(shared_from_this());

        std::cout << "=======================================" << std::endl;
        std::cout << "    ENGINE - Initializing Systems" << std::endl;
        std::cout << "=======================================" << std::endl;

        if (!m_sceneManager)
        {
            m_sceneManager = std::make_shared<SceneManager>(shared_from_this());
        }

        if (!m_windowSystem->Initialize())
        {
            throw std::runtime_error("Failed to initialize window system!");
        }

        if (!m_audioSystem->Initialize())
        {
            std::cerr << "Warning: Failed to initialize audio system" << std::endl;
        }

        std::cout << "\n=== Preloading Resources ===" << std::endl;
        auto& resourceLoader = ResourceLoader::GetInstance();
        resourceLoader.LoadAllResources(m_resourcePath);

        auto& resourceManager = ResourceManager::GetInstance();
        resourceManager.PrintResourceList();

        int width = m_windowSystem->GetWidth();
        int height = m_windowSystem->GetHeight();
        m_renderSystem->Initialize(width, height);

        m_postProcessingSystem->Initialize(width, height);

        if (m_editorMode)
        {
            m_uiSystem->Initialize(weak_from_this());
        }

        m_physicsSystem->Initialize(weak_from_this());

        // editor system created after core fully constructed
        if (m_editorMode)
        {
            m_editorSystem = std::make_shared<EditorSystem>(weak_from_this());
            if (!m_editorSystem->Initialize())
            {
                throw std::runtime_error("Failed to initialize editor system!");
            }
        }

        auto& scriptLoader = ScriptLoader::GetInstance();
        std::string scriptsRelativePath = m_resourcePath + "/scripts";
        std::string userScriptsPath = resourceManager.ResolvePath(scriptsRelativePath);
        scriptLoader.LoadScriptsFromDirectory(userScriptsPath);

        std::cout << "\n=== Registering and Loading Initial Scene ===" << std::endl;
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
        
        auto loadedScene = std::make_shared<LoadedScene>(weak_from_this(), defaultScenePath);
        SetActiveScene(loadedScene);
        loadedScene->Setup();
        loadedScene->Start();
        ProcessPendingGameObjects();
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

        if (m_activeScene && m_initialized)
        {
            // Setup scene now that resources are loaded
            if (!m_activeScene->IsSetup())
            {
                m_activeScene->Setup();
            }
            m_activeScene->Start();
            ProcessPendingGameObjects();

            LoadUIObjectsFromScene();
            ProcessPendingUIObjects();
        }
        else
        {
            ProcessPendingGameObjects();
        }

        m_started = true;
        m_running = true;

        std::cout << "      Engine started successfully" << std::endl;
        std::cout << "=======================================" << std::endl;
    }

    void Core::ProcessPendingGameObjects()
    {
        for (auto& gameObject : m_gameObjectsToAdd)
        {
            bool alreadyExists = false;
            for (const auto& existing : m_gameObjects)
            {
                if (existing.get() == gameObject.get())
                {
                    alreadyExists = true;
                    std::cerr << "Warning: attempted to add duplicate gameObject to core" << std::endl;
                    break;
                }
            }
            
            if (!alreadyExists)
            {
                m_gameObjects.push_back(gameObject);
            }
        }
        m_gameObjectsToAdd.clear();

        // start all newly added game objects
        for (auto& gameObject : m_gameObjects)
        {
            gameObject->Start();
        }
    }

    // Run called to start main game loop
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

        std::cout << "Starting engine main loop" << std::endl;

        if (m_gameStartTime == 0.0f)
        {
            m_gameStartTime = SDL_GetTicks() / 1000.0f;
        }
        m_lastFrameTime = 0.0f;
        m_currentTime = 0.0f;
        
        m_performanceFrequency = SDL_GetPerformanceFrequency();
        m_lastFrameCounter = SDL_GetPerformanceCounter();

        // Main engine loop
        while (m_running)
        {
            // handle switching between editor and game window
            HandleModeSwitching();

            // Handle Exits
            if (m_editorMode)
            {
                // Only exit application if editor is closed, If game window closed returns to editor
                if (m_windowSystem->ShouldClose() || (m_inputManager && m_inputManager->GetQuit()))
                {
                    std::cout << "Editor window closing, exiting application" << std::endl;
                    break;
                }
            }
            else
            {
                if (m_gameWindowSystem->ShouldClose() || (m_inputManager && m_inputManager->GetQuit()))
                {
                    if (m_gameWindowSystem->ShouldClose())
                    {
                        // Return to editor if game window closed
                        SwitchToEditorMode();
                        continue;
                    }
                }
            }

            CalculateDeltaTime();
            ProcessEvents();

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

            CapFrameRate();
        }

        std::cout << "Engine main loop ended" << std::endl;
    }

    void Core::HandleModeSwitching()
    {
        if (m_editorMode && m_editorSystem && m_editorSystem->RequestRunGame())
        {
            SwitchToGameMode();
        }

        if (!m_editorMode)
        {
            bool shouldClose = false;
            if (m_gameWindowSystem && m_gameWindowSystem->ShouldClose())
            {
                shouldClose = true;
                std::cout << "Game windw should close flag is set, returning to editor" << std::endl;
            }
            else if (m_inputManager && m_inputManager->GetQuit())
            {
                // quit flag set from input
                // in game mode quit to editor
                shouldClose = true;
                std::cout << "Quit requested in game mode, returning to editor" << std::endl;
            }
            
            if (shouldClose)
            {
                SwitchToEditorMode();
            }
        }
    }

    void Core::UpdateEditorMode()
    {
        if (m_editorSystem)
        {
            m_editorSystem->Update(m_deltaTime);
        }
        
        ProcessPendingGameObjects();
        
        if (m_activeScene && m_activeScene->IsActive())
        {
            m_activeScene->UpdateUI(m_deltaTime);
            m_activeScene->Update(m_deltaTime);
        }
    }

    void Core::UpdateGameMode()
    {
        ProcessPendingGameObjects();
        
        if (m_activeScene && m_activeScene->IsActive())
        {
            m_activeScene->Update(m_deltaTime);
            
            // Skip game logic updates when paused, but always update UI
            if (m_paused)
            {
                m_activeScene->UpdateUI(m_deltaTime);
            }
        }
        
        // physics before gameobjects
        if (!m_paused && m_physicsSystem && m_deltaTime > 0.0f)
        {
            m_physicsSystem->Update(m_deltaTime);
        }

        // Update GameObjects 
        if (!m_paused)
        {
            // Update only alive objects
            for (auto& gameObject : m_gameObjects)
            {
                if (gameObject->IsAlive())
                {
                    gameObject->Update(m_deltaTime);
                }
            }
        }

        RemoveDeadGameObjects();
    }

    void Core::Stop()
    {
        if (m_stopped)
        {
            return; // allready stopped, exit
        }

        // Mark as stopped first to prevent re-entry
        m_stopped = true;
        m_running = false;
        
        std::cout << "=======================================" << std::endl;
        std::cout << "    ENGINE - Shutting Down Systems" << std::endl;
        std::cout << "=======================================" << std::endl;
        
        // full system shutdown, in safe correct order

        if (m_audioSystem && m_audioSystem->IsInitialized())
        {
            std::cout << "Stopping all audio sources" << std::endl;
            std::vector<GameObjectPtr> allGameObjects;
            if (m_activeScene)
            {
                const auto& sceneGameObjects = m_activeScene->GetGameObjects();
                allGameObjects.insert(allGameObjects.end(), sceneGameObjects.begin(), sceneGameObjects.end());
            }
            allGameObjects.insert(allGameObjects.end(), m_gameObjects.begin(), m_gameObjects.end());
            
            m_audioSystem->StopAllAudio(allGameObjects);
        }
        
        std::cout << "Clearing script instances" << std::endl;
        ClearAllScriptInstances();
        
        std::cout << "Unloading script DLLs" << std::endl;
        ScriptLoader::GetInstance().UnloadAllScriptDLLs();
        
        std::cout << "Shutting down Engine API" << std::endl;
        ENGINE::API::Shutdown();
        
        std::cout << "Cleaning up UIObjects" << std::endl;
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

        std::cout << "Cleaning up GameObjects" << std::endl;
        for (auto& gameObject : m_gameObjects)
        {
            if (gameObject)
            {
                gameObject->OnDestroy();
            }
        }
        m_gameObjects.clear();
        m_gameObjectsToAdd.clear();

        std::cout << "Cleaning up active scene" << std::endl;
        if (m_activeScene)
        {
            m_activeScene->Cleanup();
        }
        
        std::cout << "Cleaning up sceneManager" << std::endl;
        if (m_sceneManager)
        {
            m_sceneManager.reset();
        }
        
        std::cout << "Cleaning up unused resources" << std::endl;
        auto& resourceManager = ResourceManager::GetInstance();
        resourceManager.CleanupUnusedFonts();
        
        // Cleanup opengl resources before destroying OpenGL contexts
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
            SDL_GL_MakeCurrent(cleanupContext->GetWindow(), cleanupContext->GetGLContext());
            
            std::cout << "Cleaning up postProcessingSystem" << std::endl;
            if (m_postProcessingSystem && m_postProcessingSystem->IsInitialized())
            {
                m_postProcessingSystem->Cleanup();
            }
            
            std::cout << "Cleaning up UISystem" << std::endl;
            if (m_uiSystem && m_uiSystem->IsInitialized())
            {
                m_uiSystem->Cleanup();
            }
            
            std::cout << "Cleaning up rendersystem resources" << std::endl;
            if (m_renderSystem)
            {
                auto renderTexture = m_renderSystem->GetRenderTexture();
                if (renderTexture)
                {
                    renderTexture->Cleanup();
                }
                
                m_renderSystem->SetShadowEnabled(false);
            }
            
            // Unbind any remaining opengl state
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            glBindVertexArray(0);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, 0);
            
            glFlush();
            glFinish();
        }
        
        std::cout << "Shutting down EditorSystem" << std::endl;
        if (m_editorSystem)
        {
            m_editorSystem->Shutdown();
        }
        
        std::cout << "Shutting down audioSystem" << std::endl;
        if (m_audioSystem)
        {
            m_audioSystem->Shutdown();
        }
        
        std::cout << "Destroying game window" << std::endl;
        if (m_gameWindowSystem)
        {
            SDL_GL_MakeCurrent(nullptr, nullptr);
            m_gameWindowSystem.reset();
        }
        
        std::cout << "Destroying editor window" << std::endl;
        if (m_windowSystem)
        {
            SDL_GL_MakeCurrent(nullptr, nullptr);
            m_windowSystem.reset();
        }
        
        std::cout << "Shutting down SDL" << std::endl;
        SDL_Quit();

        std::cout << "=======================================" << std::endl;
        std::cout << "      Engine stopped successfully" << std::endl;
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

        if (m_deltaTime > 0.1f)
        {
            m_deltaTime = 0.1f;
        }
    }

    void Core::CapFrameRate()
    {
        // Get current performance counter
        Uint64 currentCounter = SDL_GetPerformanceCounter();
        
        // time since last frame
        double elapsedTime = static_cast<double>(currentCounter - m_lastFrameCounter) / static_cast<double>(m_performanceFrequency);
        
        // Calculate wait time to meet targt frame rate
        double sleepTime = TARGET_FRAME_TIME - elapsedTime;
        
        Uint64 targetCounter = m_lastFrameCounter + static_cast<Uint64>(TARGET_FRAME_TIME * static_cast<double>(m_performanceFrequency));
        
        if (sleepTime > 0.0)
        {
            // If we need to sleep more than 1ms, use SDL_Delay
            if (sleepTime > 0.001)
            {
                // Sleep for sleepTime - 0.001 seconds to leave 1ms for precision
                SDL_Delay(static_cast<Uint32>((sleepTime - 0.001) * 1000.0));
            }
            
            // last ms use this loop for precise timing to get exactly 60fps
            while (SDL_GetPerformanceCounter() < targetCounter)
            {
                // loop nothing for ms precision
            }
            
            m_lastFrameCounter = targetCounter;
        }
        else
        {
            // Frame took longer than target time, update counter to current time rto reduce lag
            m_lastFrameCounter = currentCounter;
        }
    }

    void Core::SetupOpenGLContext(std::shared_ptr<WindowSystem> windowSystem)
    {
        if (!windowSystem) return;
        
        SDL_GL_MakeCurrent(windowSystem->GetWindow(), windowSystem->GetGLContext());
        
        glewExperimental = GL_TRUE;
        GLenum glewError = glewInit();
        if (glewError != GLEW_OK)
        {
            std::cerr << "Error reinitializing GLEW: " << glewGetErrorString(glewError) << std::endl;
        }
        
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LESS);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glEnable(GL_CULL_FACE);
        glCullFace(GL_BACK);
        glFrontFace(GL_CCW);
        glViewport(0, 0, windowSystem->GetWidth(), windowSystem->GetHeight());
    }

    void Core::InvalidateContextSpecificResources()
    {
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
        std::cout << "Switching to game mode" << std::endl;
        
        ResetGameState();
        
        std::string sceneFilePath;
        if (m_editorSystem)
        {
            sceneFilePath = m_editorSystem->GetCurrentSceneFilePath();
        }
        
        if (sceneFilePath.empty() && m_activeScene)
        {
            auto loadedScene = std::dynamic_pointer_cast<LoadedScene>(m_activeScene);
            if (loadedScene)
            {
                sceneFilePath = loadedScene->GetSceneFilePath();
            }
        }
        
        if (m_audioSystem && m_audioSystem->IsInitialized())
        {
            m_audioSystem->StopAllAudio(m_gameObjects);
        }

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
        
        // Setting up shared opengl context allows for sharing of opengl resources like shader, texture, vbos between the two window contexts
        SDL_GLContext editorContext = m_windowSystem->GetGLContext();
        if (editorContext)
        {
            // editor context
            SDL_GL_MakeCurrent(m_windowSystem->GetWindow(), editorContext);
            // share resources with current context
            SDL_GL_SetAttribute(SDL_GL_SHARE_WITH_CURRENT_CONTEXT, 1);
        }
        
        // create game window to use shared context
        m_gameWindowSystem = std::make_shared<WindowSystem>("Game", 1920, 1080);
        if (!m_gameWindowSystem->Initialize())
        {
            std::cerr << "Failed to initialize game window!" << std::endl;
            m_windowSystem->SetVisible(true);
            m_gameWindowSystem.reset();
            return;
        }
        
        SetupOpenGLContext(m_gameWindowSystem);
        
        if (!sceneFilePath.empty())
        {
            std::cout << "Loading scene from file for game mode: " << sceneFilePath << std::endl;
            auto gameScene = SceneSerializer::DeserializeScene(sceneFilePath, GetWeakCore());
            if (gameScene)
            {
                SetActiveScene(gameScene);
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
                std::cerr << "SwitchToGameMode: Failed to load scene from file: " << sceneFilePath << std::endl;
                if (m_activeScene)
                {
                    m_activeScene->Reload();
                }
            }
        }
        else if (m_activeScene)
        {
            std::cout << "No scene file path, reloading current scene" << std::endl;
            m_activeScene->Reload();
            if (m_started)
            {
                m_activeScene->Start();
                ProcessPendingGameObjects();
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
            std::cerr << "Warning: no active scene when switching to game mode!" << std::endl;
        }
        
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
            std::cerr << "Warning: no camera fouynd in scene for game mode" << std::endl;
        }
        
        int gameWidth = m_gameWindowSystem->GetWidth();
        int gameHeight = m_gameWindowSystem->GetHeight();
        
        m_renderSystem->ResizeRenderTexture(gameWidth, gameHeight);
        
        auto renderTexture = m_renderSystem->GetRenderTexture();
        if (!renderTexture || !renderTexture->IsValid())
        {
            std::cerr << "ERROR: Render texture is invalid after resize" << std::endl;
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
        // this must happen after the context switch so fonts are created in the game window context
        if (m_uiSystem->IsInitialized())
        {
            // UISystem was initialized in editor context, need to reinitialize for game context
            m_uiSystem->Cleanup();
        }
        m_uiSystem->Initialize(weak_from_this());
        
        // Load uiobjects from scene into uiSystem (after uiSystem is initialized)
        LoadUIObjectsFromScene();
        ProcessPendingUIObjects();
        
        // Update ui positions for game window size 
        if (m_activeScene && m_gameWindowSystem)
        {
            m_activeScene->UpdateUIAnchors(m_gameWindowSystem->GetWidth(), m_gameWindowSystem->GetHeight());
        }
        
        if (sceneCamera)
        {
            auto cameraComp = sceneCamera->GetComponent<CameraComponent>();
            if (cameraComp)
            {
                float aspect = static_cast<float>(gameWidth) / static_cast<float>(gameHeight);
                cameraComp->SetAspectRatio(aspect);
            }
        }
        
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
        
        std::cout << "Switched to game mode ,Game window created and visible" << std::endl;
    }

    void Core::RequestReturnToEditor()
    {
        if (!m_editorMode && m_gameWindowSystem)
        {
            std::cout << "Return to editor requested from game mode" << std::endl;
            m_gameWindowSystem->SetShouldClose(true);
        }
    }

    void Core::RequestExit()
    {
        // Request to exit the application
        // This sets m_running = false, which will cause the main loop to exit
        if (m_running)
        {
            std::cout << "Exit requested  will exit after current frame completes" << std::endl;
            m_running = false;
        }
    }

    void Core::ResetGameState()
    {
        m_paused = false;
        float currentSDLTime = SDL_GetTicks() / 1000.0f;
        m_gameStartTime = currentSDLTime;
        m_lastFrameTime = 0.0f;
        m_currentTime = 0.0f;
        m_deltaTime = 0.0f;
        m_lastFrameCounter = SDL_GetPerformanceCounter();
        std::cout << "Game state reset time will start from 0" << std::endl;
    }

    void Core::RestartActiveScene()
    {
        if (m_activeScene)
        {
            std::cout << "Restarting active scene" << std::endl;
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
        // used when returning to editor mode to restore original transforms
        if (m_activeScene)
        {
            std::cout << "Reloading active scene to restore original state" << std::endl;
            
            // Stop all audio before reloading scene
            if (m_audioSystem && m_audioSystem->IsInitialized())
            {
                m_audioSystem->StopAllAudio(m_gameObjects);
            }
            
            m_activeScene->Reload();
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
        std::cout << "Switching to editor mode" << std::endl;
        
        if (m_inputManager)
        {
            m_inputManager->SetQuit(false); //stop program from quiting when exiting game window
        }
        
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
        
        if (m_uiSystem && m_uiSystem->IsInitialized())
        {
            std::cout << "Cleaning up uisystem before switching contexts" << std::endl;
            m_uiSystem->Cleanup();
        }
        
        if (m_audioSystem && m_audioSystem->IsInitialized())
        {
            m_audioSystem->StopAllAudio(m_gameObjects);
        }

        for (auto& gameObject : m_gameObjects)
        {
            gameObject->OnDestroy();
        }
        m_gameObjects.clear();
        m_gameObjectsToAdd.clear();
        
        // Destroy game window and its context
        if (m_gameWindowSystem)
        {
            // Cleanup context-specific OpenGL resources before destroying the context
            if (m_postProcessingSystem && m_postProcessingSystem->IsInitialized())
            {
                std::cout << "Cleaning up PostProcessingSystem resources before destroying game context" << std::endl;
                // Make game context current to cleanup OpenGL resources
                SDL_GL_MakeCurrent(m_gameWindowSystem->GetWindow(), m_gameWindowSystem->GetGLContext());
                m_postProcessingSystem->Cleanup();
            }
            
            // stop using game window context
            SDL_GL_MakeCurrent(nullptr, nullptr);
            
            m_gameWindowSystem->SetShouldClose(false);
            
            // Destroy the game window
            m_gameWindowSystem.reset();
            std::cout << "Game window destroyed and context released" << std::endl;
        }
        
        SetupOpenGLContext(m_windowSystem);
        
        int editorWidth = m_windowSystem->GetWidth();
        int editorHeight = m_windowSystem->GetHeight();
        
        if (m_editorSystem)
        {
            m_editorSystem->ResetSceneViewSize();
        }
       
        
        // Reinitialize post-processing systems fullscreen quad for editor context
        // VAOs need to be recreated in the editor context
        if (m_postProcessingSystem->IsInitialized())
        {
            m_postProcessingSystem->ReinitializeFullscreenQuad();
        }
        
        InvalidateContextSpecificResources();
       
        if (!m_uiSystem->IsInitialized())
        {
            m_uiSystem->Initialize(weak_from_this());
        }
        
        if (m_activeScene)
        {
            m_activeScene->Reload(); // will fully reload and setup scene again
            // Start the scene if engine is already started (for preview)
            if (m_started)
            {
                m_activeScene->Start();

                ProcessPendingGameObjects();

                LoadUIObjectsFromScene();

                ProcessPendingUIObjects();
                
                // Restore UI positions to editor viewport size after reload
                if (m_editorSystem)
                {
                    int viewportWidth, viewportHeight;
                    m_editorSystem->GetSceneViewSize(viewportWidth, viewportHeight);
                    m_activeScene->UpdateUIAnchors(viewportWidth, viewportHeight);
                }
            }
            std::cout << "Editor mode: Scene reloaded, GameObjects count: " << m_gameObjects.size() << ", UIObjects count: " << m_uiObjects.size() << std::endl;
        }
        else
        {
            std::cerr << "Warning: No active scene when switching to editor mode" << std::endl;
        }
        
        m_windowSystem->SetVisible(true);
        
        if (m_editorSystem)
        {
            m_editorSystem->SetSelectedGameObject(nullptr);
            m_editorSystem->SetSelectedUIObject(nullptr);
        }
        
        m_editorMode = true;
        if (m_editorSystem)
        {
            m_editorSystem->SetEditorMode(true);
        }
        
        if (m_inputManager)
        {
            m_inputManager->ResetAllState();
        }

        // Unlock mouse and show cursor when returning to editor
        m_inputManager->SetMouseLock(false);
        m_inputManager->ShowCursor(true);
        
        m_running = true;
        
        std::cout << "Returned to editor mode, Editor window restored and visible, scene reloaded" << std::endl;
    }

    void Core::ProcessEvents()
    {
        std::shared_ptr<WindowSystem> activeWindow = m_editorMode ? m_windowSystem : m_gameWindowSystem;
        if (!activeWindow) return;

        static int prevWidth = activeWindow->GetWidth();
        static int prevHeight = activeWindow->GetHeight();

        if (m_inputManager)
        {
            m_inputManager->ResetFrameState();
        }

        SDL_Event event;
        while (SDL_PollEvent(&event))
        {
            if (m_editorMode && m_editorSystem)
            {
                bool imguiHandled = ImGui_ImplSDL2_ProcessEvent(&event);
                bool isRelativeMouseMode = SDL_GetRelativeMouseMode() == SDL_TRUE;
                bool shouldAlwaysProcess = 
                    (event.type == SDL_MOUSEMOTION && isRelativeMouseMode) ||
                    event.type == SDL_WINDOWEVENT || 
                    event.type == SDL_QUIT;
                if (!imguiHandled || shouldAlwaysProcess)
                {
                    if (m_inputManager)
                    {
                        m_inputManager->ProcessEvent(event);
                    }
                }
            }
            else
            {
                if (event.type == SDL_WINDOWEVENT)
                {
                    if (event.window.event == SDL_WINDOWEVENT_CLOSE)
                    {
                        if (m_gameWindowSystem && event.window.windowID == SDL_GetWindowID(m_gameWindowSystem->GetWindow()))
                        {
                            std::cout << "game window close button clickd returning to editor" << std::endl;
                            m_gameWindowSystem->SetShouldClose(true);
                            continue;
                        }
                    }
                }
                
                if (m_inputManager)
                {
                    m_inputManager->ProcessEvent(event);
                }
            }
        }

        activeWindow->HandleEvents();

        int currentWidth = activeWindow->GetWidth();
        int currentHeight = activeWindow->GetHeight();
        
        if (currentWidth != prevWidth || currentHeight != prevHeight)
        {
            // Editor mode the render texure is managed by editor system to match view window size, in game mode its the window size
            if (!m_editorMode)
            {
                m_renderSystem->ResizeRenderTexture(currentWidth, currentHeight);
                m_postProcessingSystem->Resize(currentWidth, currentHeight);
            }
            
            // Update UI anchors for all scenes when window resizes
            if (m_activeScene)
            {
                if (m_editorMode && m_editorSystem)
                {
                    int viewportWidth, viewportHeight;
                    m_editorSystem->GetSceneViewSize(viewportWidth, viewportHeight);
                    if (viewportWidth > 0 && viewportHeight > 0)
                    {
                        m_activeScene->UpdateUIAnchors(viewportWidth, viewportHeight);
                    }
                    else
                    {
                        m_activeScene->UpdateUIAnchors(currentWidth, currentHeight);
                    }
                }
                else
                {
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

        // Editor mode
        if (m_editorMode && m_editorSystem)
        {
            SDL_GL_MakeCurrent(m_windowSystem->GetWindow(), m_windowSystem->GetGLContext());
            
            //begin scene rendering to render texture
            m_renderSystem->BeginSceneRender(m_activeScene);
            
            // Clear active camera so UpdateCameraMatrices() doesrt overwrite editor camera
            m_renderSystem->SetActiveCamera(nullptr);
            
            // Set editor camera for rendering
            auto editorCamera = m_editorSystem->GetEditorCamera();
            if (editorCamera)
            {
                // get view matrices every frame
                glm::mat4 viewMatrix = editorCamera->GetViewMatrix();
                glm::mat4 projMatrix = editorCamera->GetProjectionMatrix();
                
                m_renderSystem->SetViewMatrix(viewMatrix);
                m_renderSystem->SetProjectionMatrix(projMatrix);
            }
            else
            {
                std::cerr << "WARNING: Editor camera is null in editor mode rendering" << std::endl;
            }
            
            m_renderSystem->DrawEntities(m_gameObjects);
            m_renderSystem->EndSceneRender();

            // handle postprocessing view in editor
            if (m_editorSystem->IsViewPostProcessingEnabled() && m_postProcessingSystem && m_postProcessingSystem->IsEnabled())
            {
                int sceneViewWidth, sceneViewHeight;
                m_editorSystem->GetSceneViewSize(sceneViewWidth, sceneViewHeight);
                
                if (sceneViewWidth > 0 && sceneViewHeight > 0)
                {
                    auto postProcessedTexture = m_editorSystem->GetPostProcessedTexture();
                    bool needsCreate = !postProcessedTexture || !postProcessedTexture->IsValid();
                    bool needsResize = !needsCreate && (postProcessedTexture->GetWidth() != sceneViewWidth || postProcessedTexture->GetHeight() != sceneViewHeight);
                    
                    if (needsCreate)
                    {
                        postProcessedTexture = std::make_shared<RenderTexture>();
                        if (!postProcessedTexture->Create(sceneViewWidth, sceneViewHeight))
                        {
                            std::cerr << "Core: Failed to create post-processed render texture" << std::endl;
                        }
                        m_editorSystem->SetPostProcessedTexture(postProcessedTexture);
                    }
                    else if (needsResize)
                    {
                        postProcessedTexture->Resize(sceneViewWidth, sceneViewHeight);
                    }
                    
                    if (m_postProcessingSystem->IsInitialized())
                    {
                        m_postProcessingSystem->Resize(sceneViewWidth, sceneViewHeight);
                    }
                    else
                    {
                        m_postProcessingSystem->Initialize(sceneViewWidth, sceneViewHeight);
                    }
                    
                    auto renderTexture = m_renderSystem->GetRenderTexture();
                    if (renderTexture && renderTexture->IsValid() && postProcessedTexture && postProcessedTexture->IsValid())
                    {
                        auto colorTexture = renderTexture->GetColorTexture();
                        if (colorTexture && colorTexture->id() != 0)
                        {
                            // hardcoded, needs to be generalised
                            m_postProcessingSystem->ApplyBloom(colorTexture, postProcessedTexture);
                        }
                    }
                }
            }

            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            glViewport(0, 0, activeWindow->GetWidth(), activeWindow->GetHeight());

            m_editorSystem->Render();
        }
        // Game Mode
        else
        {
            if (m_gameWindowSystem)
            {
                SDL_GL_MakeCurrent(m_gameWindowSystem->GetWindow(), m_gameWindowSystem->GetGLContext());
            }
            
            m_renderSystem->BeginSceneRender(m_activeScene);
            auto activeCamera = m_renderSystem->GetActiveCamera();
            if (!activeCamera)
            {
                std::cerr << "WARNING: No active camera in game mode rendering" << std::endl;
            }
            else
            {
                m_renderSystem->UpdateCameraMatrices();
            }
            
            m_renderSystem->DrawEntities(m_gameObjects);
            m_renderSystem->EndSceneRender();
        
            if (m_gameWindowSystem)
            {
                SDL_GL_MakeCurrent(m_gameWindowSystem->GetWindow(), m_gameWindowSystem->GetGLContext());
            }
        
            auto renderTexture = m_renderSystem->GetRenderTexture();
            if (renderTexture && renderTexture->IsValid())
            {
                glBindFramebuffer(GL_FRAMEBUFFER, 0);
                glViewport(0, 0, activeWindow->GetWidth(), activeWindow->GetHeight());
                activeWindow->Clear(0.0f, 0.0f, 0.0f, 1.0f);
                if (m_postProcessingSystem)
                {
                    auto colorTexture = renderTexture->GetColorTexture();
                    if (colorTexture && colorTexture->id() != 0)
                    {
                        // hardcoded need to be generalised for postprocessing
                        m_postProcessingSystem->ApplyBloom(colorTexture);
                    }
                    else
                    {
                        std::cerr << "ERROR: Render texture color texture is invalid" << std::endl;
                    }
                }
                else
                {
                    std::cerr << "ERROR: post-processing system not available" << std::endl;
                }
            }
            else
            {
                std::cerr << "ERROR: Render texture is invalid in game mod cannot render scene." << std::endl;
                glBindFramebuffer(GL_FRAMEBUFFER, 0);
                glViewport(0, 0, activeWindow->GetWidth(), activeWindow->GetHeight());
                activeWindow->Clear(0.0f, 0.0f, 0.0f, 1.0f);
            }

            if (m_uiSystem && m_uiSystem->IsInitialized() && m_inputManager)
            {
                m_uiSystem->Update(m_inputManager, activeWindow->GetWidth(), activeWindow->GetHeight());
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
        
        // find the firdst available name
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
        
        auto gameObject = std::make_shared<GameObject>(weak_from_this(), candidateName);
        AddGameObject(gameObject);
        return gameObject;
    }

    void Core::AddGameObject(GameObjectPtr gameObject)
    {
        m_gameObjectsToAdd.push_back(gameObject);
    }

    void Core::RemoveGameObject(GameObjectPtr gameObject)
    {
        gameObject->Kill();
    }

    void Core::RemoveDeadGameObjects()
    {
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
            std::remove_if(m_gameObjects.begin(), m_gameObjects.end(), [](const GameObjectPtr& object) 
                { return !object->IsAlive();} ), m_gameObjects.end() );
    }

    const std::vector<GameObjectPtr>& Core::GetGameObjects() const
    {
        return m_gameObjects;
    }

    UIObjectPtr Core::CreateUIObject()
    {
        std::string uniqueName = "UIObject";
        int count = 0;
        std::string candidateName = uniqueName + "_0";
        
        // find the first available name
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
        
        auto uiObject = std::make_shared<UIObject>(weak_from_this(), candidateName);
        AddUIObject(uiObject);
        return uiObject;
    }

    void Core::AddUIObject(UIObjectPtr uiObject)
    {
        m_uiObjectsToAdd.push_back(uiObject);
    }

    void Core::RemoveUIObject(UIObjectPtr uiObject)
    {
        if (uiObject)
        {
            uiObject->Kill();
        }
    }

    void Core::RemoveDeadUIObjects()
    {
        // remove dead UIObjects from core storage
        m_uiObjects.erase(
            std::remove_if(m_uiObjects.begin(), m_uiObjects.end(), [](const UIObjectPtr& uiObject) { return !uiObject || !uiObject->IsAlive(); }), m_uiObjects.end()
        );
    }

    const std::vector<UIObjectPtr>& Core::GetUIObjects() const
    {
        return m_uiObjects;
    }

    void Core::ProcessPendingUIObjects()
    {
        for (auto& uiObject : m_uiObjectsToAdd)
        {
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

        m_uiSystem->ClearUIObjects();
        m_uiObjects.clear();
        m_uiObjectsToAdd.clear();

        for (auto& uiObject : sceneUIObjects)
        {
            if (uiObject && uiObject->IsAlive())
            {
                bool alreadyInCore = false;
                for (const auto& existing : m_uiObjects)
                {
                    if (existing.get() == uiObject.get())
                    {
                        alreadyInCore = true;
                        std::cout << "Warning: Attempted to add duplicate UIObject to Core" << std::endl;
                        break;
                    }
                }
                
                if (!alreadyInCore)
                {
                    m_uiObjects.push_back(uiObject);
                }
                m_uiSystem->AddUIObject(uiObject);
            }
        }
    }

    UIObjectPtr Core::GetUIObjectByName(const std::string& name) const
    {
        if (name.empty())
        {
            return nullptr;
        }
        for (const auto& uiObject : m_uiObjects)
        {
            if (uiObject && uiObject->IsAlive() && uiObject->GetName() == name)
            {
                return uiObject;
            }
        }
        return nullptr;
    }

    void Core::SetActiveScene(ScenePtr scene)
    {
        // Stop all audio before clearing gameObjects when switching scenes
        if (m_audioSystem && m_audioSystem->IsInitialized())
        {
            m_audioSystem->StopAllAudio(m_gameObjects);
        }

        // Clear all GameObjects from Core when switching scenes
        // this ensures clean state for the new scene
        for (auto& gameObject : m_gameObjects)
        {
            gameObject->OnDestroy();
        }
        m_gameObjects.clear();
        m_gameObjectsToAdd.clear();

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

        // cleanup previous scene if it exists
        if (m_activeScene)
        {
            m_activeScene->Cleanup();
        }

        m_activeScene = scene;
        if (m_activeScene)
        {
            m_activeScene->SetActive(true);
            
            if (m_initialized)
            {
                m_activeScene->Setup();
            }
            
            if (m_started)
            {
                m_activeScene->Start();
                ProcessPendingGameObjects();
                LoadUIObjectsFromScene();
                ProcessPendingUIObjects();
            }
        }
    }

    void Core::ClearAllScriptInstances()
    {
        for (auto& gameObject : m_gameObjects)
        {
            if (gameObject)
            {
                auto scriptComponent = gameObject->GetComponent<ScriptComponent>();
                if (scriptComponent)
                {
                    scriptComponent->ClearScriptInstance();
                }
            }
        }

        for (auto& uiObject : m_uiObjects)
        {
            if (uiObject)
            {
                auto buttonComponent = uiObject->GetComponent<UIButtonComponent>();
                if (buttonComponent)
                {
                    buttonComponent->ClearScriptInstance();
                }
            }
        }
    }
}