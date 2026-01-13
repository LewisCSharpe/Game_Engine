#include "Core.h"
#include "GameObject.h"
#include "Scene.h"
#include "SceneManager.h"
#include "SimpleTestScene.h"
#include "ResourceLoader.h"
#include "ResourceManager.h"
#include "WindowSystem.h"
#include "RenderSystem.h"
#include "PostProcessingSystem.h"
#include "UISystem.h"
#include "InputManager.h"
#include "EditorSystem.h"
#include <imgui_impl_sdl2.h>
#include <GL/glew.h>

#include <algorithm>
#include <SDL2/SDL.h>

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

        std::cout << "=======================================" << std::endl;
        std::cout << "    ENGINE - Initializing Systems" << std::endl;
        std::cout << "=======================================" << std::endl;

        // Initialize window system first (creates OpenGL context)
        // This must happen before loading resources that require OpenGL (fonts, textures)
        if (!m_windowSystem->Initialize())
        {
            throw std::runtime_error("Failed to initialize window system!");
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

        // NOTE: UISystem initialization is deferred until game mode
        // This prevents font textures from being created in the editor context
        // UISystem will be initialized in SwitchToGameMode() when the game window is created

        // Create and initialize editor system (after Core is fully constructed)
        if (m_editorMode)
        {
            m_editorSystem = std::make_shared<EditorSystem>(weak_from_this());
            if (!m_editorSystem->Initialize())
            {
                throw std::runtime_error("Failed to initialize editor system!");
            }
        }

        // Create and load initial scene
        // Note: SceneManager creates its own Core, so for now we'll manually set up the scene
        // The scene will be loaded and visible in editor mode, but won't update until game mode
        std::cout << "\n=== Loading Initial Scene ===" << std::endl;
        auto simpleTestScene = std::make_shared<SimpleTestScene>(weak_from_this());
        SetActiveScene(simpleTestScene);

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
            if (!m_activeScene->IsSetup())
            {
                m_activeScene->Setup();
            }
            m_activeScene->Start();
        }
        else
        {
            // Legacy: Add pending game objects
            for (auto& gameObject : m_gameObjectsToAdd)
            {
                m_gameObjects.push_back(gameObject);
            }
            m_gameObjectsToAdd.clear();

            // Start all game objects
            for (auto& gameObject : m_gameObjects)
            {
                gameObject->Start();
            }
        }

        m_started = true;
        m_running = true;

        std::cout << "Engine started successfully" << std::endl;
        std::cout << "=======================================" << std::endl;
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

        // Initialize timing
        m_lastFrameTime = SDL_GetTicks() / 1000.0f;

        // Main engine loop
        // Check the appropriate window based on current mode
        while (m_running && 
               (m_editorMode ? !m_windowSystem->ShouldClose() : (m_gameWindowSystem && !m_gameWindowSystem->ShouldClose())) &&
               (!m_inputManager || !m_inputManager->GetQuit()))
        {
            // Check for editor mode switching (Run button clicked)
            if (m_editorMode && m_editorSystem && m_editorSystem->RequestRunGame())
            {
                // Switch to game mode: create game window
                SwitchToGameMode();
            }

            // Calculate delta time
            CalculateDeltaTime();

            // Process window events (for current active window)
            ProcessEvents();

            // Update game logic
            Update(m_deltaTime);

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

            // Check if we should return to editor mode (game closed)
            if (!m_editorMode)
            {
                // Check if game window should close (either from close button or quit request)
                bool shouldClose = false;
                if (m_gameWindowSystem && m_gameWindowSystem->ShouldClose())
                {
                    shouldClose = true;
                    std::cout << "Game window should close flag is set" << std::endl;
                }
                else if (m_inputManager && m_inputManager->GetQuit())
                {
                    // Only quit if it's not from the game window (which we handle via window close event)
                    // If quit is set but window close isn't, it might be from ESC key or other input
                    shouldClose = true;
                    std::cout << "Quit requested in game mode" << std::endl;
                }
                
                if (shouldClose)
                {
                    // Return to editor mode: destroy game window
                    SwitchToEditorMode();
                }
            }

            // capping framerate TODO
        }

        std::cout << "Engine main loop ended" << std::endl;
    }

    void Core::Stop()
    {
        if (m_running)
        {
            m_running = false;

            // Destroy game window if it exists
            if (m_gameWindowSystem)
            {
                SDL_GL_MakeCurrent(nullptr, nullptr);
                m_gameWindowSystem.reset();
            }

            // Shutdown editor system before destroying OpenGL context
            if (m_editorSystem)
            {
                m_editorSystem->Shutdown();
            }

            // Cleanup active scene if available
            if (m_activeScene)
            {
                m_activeScene->Cleanup();
            }

            // Cleanup all game objects (legacy)
            for (auto& gameObject : m_gameObjects)
            {
                gameObject->OnDestroy();
            }
            m_gameObjects.clear();

            // Shutdown SDL (only once, when engine stops)
            SDL_Quit();

            std::cout << "=======================================" << std::endl;
            std::cout << "Engine stopped" << std::endl;
        }
    }

    void Core::CalculateDeltaTime()
    {
        float currentTime = SDL_GetTicks() / 1000.0f;
        m_deltaTime = currentTime - m_lastFrameTime;
        m_currentTime = currentTime;
        m_lastFrameTime = currentTime;

        // Cap delta time to avoid spiral of death
        if (m_deltaTime > 0.1f)
        {
            m_deltaTime = 0.1f;
        }
    }

    void Core::SwitchToGameMode()
    {
        std::cout << "Switching to game mode..." << std::endl;
        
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
        
        // Switch OpenGL context to game window
        SDL_GL_MakeCurrent(m_gameWindowSystem->GetWindow(), m_gameWindowSystem->GetGLContext());
        
        // Reinitialize GLEW for the new context (needed when switching contexts)
        glewExperimental = GL_TRUE;
        GLenum glewError = glewInit();
        if (glewError != GLEW_OK)
        {
            std::cerr << "Error reinitializing GLEW in game context: " << glewGetErrorString(glewError) << std::endl;
        }
        else
        {
            std::cout << "GLEW reinitialized successfully for game window" << std::endl;
        }
        
        // Reinitialize OpenGL state for the new context
        // Enable depth testing
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LESS);
        
        // Enable blending for transparency
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        
        // Enable face culling
        glEnable(GL_CULL_FACE);
        glCullFace(GL_BACK);
        glFrontFace(GL_CCW);
        
        // Set viewport
        glViewport(0, 0, m_gameWindowSystem->GetWidth(), m_gameWindowSystem->GetHeight());
        
        // Reset render system state for game mode first
        // Find and set the scene's camera as active camera (this will clear manual matrices flag)
        GameObjectPtr sceneCamera = nullptr;
        if (m_activeScene && m_activeScene->IsActive())
        {
            const auto& gameObjects = m_activeScene->GetGameObjects();
            for (const auto& gameObject : gameObjects)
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
        }
        else
        {
            std::cerr << "Warning: No active scene when switching to game mode!" << std::endl;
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
        if (renderTexture)
        {
            if (renderTexture->IsValid())
            {
                std::cout << "Render texture is valid for game window (" << gameWidth << "x" << gameHeight << ")" << std::endl;
            }
            else
            {
                std::cerr << "ERROR: Render texture is NOT valid after resize!" << std::endl;
            }
        }
        else
        {
            std::cerr << "ERROR: Render texture is null!" << std::endl;
        }
        
        // Reinitialize post-processing system for the new context
        // Even with shared contexts, we need to ensure fullscreen quad is initialized
        // VAOs should be shared, but let's verify everything is set up
        if (!m_postProcessingSystem->IsInitialized())
        {
            std::cout << "PostProcessingSystem not initialized, initializing now..." << std::endl;
            m_postProcessingSystem->Initialize(gameWidth, gameHeight);
        }
        else
        {
            // Resize will recreate render textures
            m_postProcessingSystem->Resize(gameWidth, gameHeight);
            
            // Reinitialize fullscreen quad for the new context
            // Even with shared contexts, sometimes VAOs need to be recreated
            // This is safer than assuming they'll work across contexts
            std::cout << "PostProcessingSystem resized for game window" << std::endl;
            
            // Force reinitialize fullscreen quad to ensure it works in the new context
            // This is a workaround for potential VAO sharing issues
            m_postProcessingSystem->ReinitializeFullscreenQuad();
            
            // Debug: Verify shaders are loaded and compile them if needed
            // With shared contexts, shaders should be shared, but we need to ensure they're compiled
            auto& resourceManager = ResourceManager::GetInstance();
            auto postProcShader = resourceManager.GetShader("PostProcessing");
            if (!postProcShader)
            {
                std::cerr << "WARNING: PostProcessing shader not found after context switch!" << std::endl;
            }
            else
            {
                // Force shader compilation by calling Use() in the new context
                // This ensures the shader program is valid in the game window context
                postProcShader->Use();
                GLuint programId = postProcShader->getProgramId();
                std::cout << "PostProcessing shader is available (ID: " << programId << ")" << std::endl;
                
                if (programId == 0)
                {
                    std::cerr << "ERROR: PostProcessing shader program ID is 0 after compilation!" << std::endl;
                }
            }
        }
        
        std::cout << "Render systems resized/recreated for game window (" << gameWidth << "x" << gameHeight << ")" << std::endl;
        
        // CRITICAL: Invalidate all model VAOs so they get recreated in the new context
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
        
        // Initialize UI system in game context (fonts/textures will be created in this context)
        // This must happen AFTER the context switch so fonts are created in the game window context
        if (!m_uiSystem->IsInitialized())
        {
            std::cout << "Initializing UISystem in game context..." << std::endl;
            m_uiSystem->Initialize(weak_from_this());
        }
        else
        {
            std::cout << "UISystem already initialized, reinitializing for game context..." << std::endl;
            // UISystem was initialized in editor context, need to reinitialize for game context
            m_uiSystem->Cleanup();
            m_uiSystem->Initialize(weak_from_this());
        }
        
        // Now that UISystem is initialized in game context, create UI elements for the active scene
        // This ensures fonts and textures are created in the game context
        // IMPORTANT: Clear existing buttons first so they can be recreated
        if (m_activeScene && m_activeScene->IsActive())
        {
            // Try to cast to SimpleTestScene and clear/reset buttons
            auto simpleScene = std::dynamic_pointer_cast<SimpleTestScene>(m_activeScene);
            if (simpleScene)
            {
                // Clear existing buttons so they can be recreated
                simpleScene->ClearGUIButtons();
                
                std::cout << "Creating GUI buttons for SimpleTestScene in game context..." << std::endl;
                simpleScene->CreateGUIButtons();
            }
        }
        
        // Debug: Print camera and scene info
        if (sceneCamera)
        {
            auto transform = sceneCamera->GetComponent<TransformComponent>();
            if (transform)
            {
                auto pos = transform->GetPosition();
                auto rot = transform->GetRotation();
                std::cout << "Scene camera position: (" << pos.x << ", " << pos.y << ", " << pos.z << ")" << std::endl;
                std::cout << "Scene camera rotation: (" << rot.x << ", " << rot.y << ", " << rot.z << ")" << std::endl;
            }
        }
        
        if (m_activeScene)
        {
            std::cout << "Active scene has " << m_activeScene->GetGameObjects().size() << " game objects" << std::endl;
        }
        
        // Ensure camera aspect ratio is updated for game window
        if (sceneCamera)
        {
            auto cameraComp = sceneCamera->GetComponent<CameraComponent>();
            if (cameraComp)
            {
                float aspect = static_cast<float>(gameWidth) / static_cast<float>(gameHeight);
                cameraComp->SetAspectRatio(aspect);
                std::cout << "Updated camera aspect ratio to " << aspect << " for game window" << std::endl;
            }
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

    void Core::SwitchToEditorMode()
    {
        std::cout << "Switching back to editor mode..." << std::endl;
        
        // Clean up UI system resources created in game context
        // This ensures fonts and textures are properly cleaned up
        if (m_uiSystem && m_uiSystem->IsInitialized())
        {
            std::cout << "Cleaning up UISystem before switching contexts..." << std::endl;
            m_uiSystem->Cleanup();
        }
        
        // Destroy game window and its context
        if (m_gameWindowSystem)
        {
            // Make sure we're not using the game window context anymore
            SDL_GL_MakeCurrent(nullptr, nullptr);
            
            // Destroy the game window (this will also destroy its OpenGL context)
            m_gameWindowSystem.reset();
            std::cout << "Game window destroyed" << std::endl;
        }
        
        // Switch OpenGL context back to editor window
        SDL_GL_MakeCurrent(m_windowSystem->GetWindow(), m_windowSystem->GetGLContext());
        
        // Reinitialize GLEW for the editor context (needed when switching back from game context)
        glewExperimental = GL_TRUE;
        GLenum glewError = glewInit();
        if (glewError != GLEW_OK)
        {
            std::cerr << "Error reinitializing GLEW in editor context: " << glewGetErrorString(glewError) << std::endl;
        }
        else
        {
            std::cout << "GLEW reinitialized successfully for editor window" << std::endl;
        }
        
        // Reinitialize OpenGL state for the editor context
        // Enable depth testing
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LESS);
        
        // Enable blending for transparency
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        
        // Enable face culling
        glEnable(GL_CULL_FACE);
        glCullFace(GL_BACK);
        glFrontFace(GL_CCW);
        
        // Set viewport
        int editorWidth = m_windowSystem->GetWidth();
        int editorHeight = m_windowSystem->GetHeight();
        glViewport(0, 0, editorWidth, editorHeight);
        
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
            m_postProcessingSystem->Resize(defaultSceneViewWidth, defaultSceneViewHeight);
            std::cout << "Created default render texture (" << defaultSceneViewWidth << "x" << defaultSceneViewHeight << ") - will be resized by EditorSystem" << std::endl;
        }
        
        // Reinitialize post-processing system's fullscreen quad for editor context
        // VAOs need to be recreated in the editor context
        if (m_postProcessingSystem->IsInitialized())
        {
            m_postProcessingSystem->ReinitializeFullscreenQuad();
            std::cout << "PostProcessingSystem fullscreen quad reinitialized for editor context" << std::endl;
        }
        
        // CRITICAL: Invalidate all model VAOs so they get recreated in the editor context
        // VAOs are context-specific, so they need to be recreated when switching contexts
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
        std::cout << "Invalidated " << invalidatedCount << " model VAOs for editor context" << std::endl;
        
        // Verify render texture is valid
        if (renderTexture)
        {
            if (renderTexture->IsValid())
            {
                std::cout << "Render texture is valid for editor window (" << editorWidth << "x" << editorHeight << ")" << std::endl;
            }
            else
            {
                std::cerr << "ERROR: Render texture is NOT valid after resize!" << std::endl;
            }
        }
        else
        {
            std::cerr << "ERROR: Render texture is null!" << std::endl;
        }
        
        // Show editor window
        m_windowSystem->SetVisible(true);
        
        // Switch back to editor mode
        m_editorMode = true;
        if (m_editorSystem)
        {
            m_editorSystem->SetEditorMode(true);
        }
        
        // Reset quit flag - we're returning to editor, not quitting
        if (m_inputManager)
        {
            m_inputManager->SetQuit(false);
        }
        m_running = true;  // Keep running in editor
        
        std::cout << "Returned to editor mode - Editor window restored" << std::endl;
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
                
                // Always process window events and quit events in InputManager
                // For other events, only process if ImGui didn't handle them
                if (!imguiHandled || event.type == SDL_WINDOWEVENT || event.type == SDL_QUIT)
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
            // Resize render textures
            m_renderSystem->ResizeRenderTexture(currentWidth, currentHeight);
            m_postProcessingSystem->Resize(currentWidth, currentHeight);
            
            prevWidth = currentWidth;
            prevHeight = currentHeight;
        }
    }

    void Core::Update(float deltaTime)
    {
        if (!m_running) return;

        // Update editor system if in editor mode
        if (m_editorMode && m_editorSystem)
        {
            m_editorSystem->Update(deltaTime);
        }

        // Only update game logic when NOT in editor mode
        // In editor mode, scenes are loaded and visible but not updating
        if (!m_editorMode)
        {
            // Update active scene if available
            if (m_activeScene && m_activeScene->IsActive())
            {
                // Skip game logic updates when paused, but always update UI
                if (!m_paused)
                {
                    m_activeScene->Update(deltaTime);
                }
                else
                {
                    // When paused, only update UI-related scene methods
                    // This allows pause menus and UI interactions to work while paused
                    m_activeScene->UpdateUI(deltaTime);
                }
            }
            else
            {
                // Legacy: Add pending game objects
                for (auto& gameObject : m_gameObjectsToAdd)
                {
                    m_gameObjects.push_back(gameObject);
                    if (m_started)
                    {
                        gameObject->Start();
                    }
                }
                m_gameObjectsToAdd.clear();

                // Skip game logic updates when paused
                if (!m_paused)
                {
                    // Update all alive game objects
                    for (auto& gameObject : m_gameObjects)
                    {
                        if (gameObject->IsAlive())
                        {
                            gameObject->Update(deltaTime);
                        }
                    }
                }

                // Remove dead game objects
                RemoveDeadGameObjects();
            }
        }
    }

    void Core::Draw()
    {
        if (!m_running) return;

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
            m_renderSystem->BeginSceneRender();
            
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
            if (m_activeScene && m_activeScene->IsActive())
            {
                m_renderSystem->DrawEntities(m_activeScene->GetGameObjects());
            }
            else
            {
                m_renderSystem->DrawEntities(m_gameObjects);
            }
            
            // Step 3: End scene rendering
            m_renderSystem->EndSceneRender();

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
            m_renderSystem->BeginSceneRender();
            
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
            // Use active scene's game objects if available, otherwise use legacy storage
            if (m_activeScene && m_activeScene->IsActive())
            {
                const auto& gameObjects = m_activeScene->GetGameObjects();
                int renderableCount = 0;
                for (const auto& go : gameObjects)
                {
                    if (go->IsAlive() && go->HasComponent<RenderComponent>())
                    {
                        renderableCount++;
                    }
                }
                
                // Debug: Log renderable objects and their positions (only occasionally to avoid spam)
                static int frameCount = 0;
                frameCount++;
                if (frameCount % 60 == 0)
                {
                    std::cout << "Game mode: Rendering " << renderableCount << " renderable objects" << std::endl;
                    for (const auto& go : gameObjects)
                    {
                        if (go->IsAlive() && go->HasComponent<RenderComponent>())
                        {
                            auto transform = go->GetComponent<TransformComponent>();
                            if (transform)
                            {
                                auto pos = transform->GetPosition();
                                std::cout << "  Object at: (" << pos.x << ", " << pos.y << ", " << pos.z << ")" << std::endl;
                            }
                        }
                    }
                }
                
                m_renderSystem->DrawEntities(gameObjects);
            }
            else
            {
                std::cerr << "WARNING: No active scene in game mode!" << std::endl;
                m_renderSystem->DrawEntities(m_gameObjects);
            }
            
            // Step 3: End scene rendering
            m_renderSystem->EndSceneRender();

            // Step 4: Apply post-processing (bloom) to the scene texture
        // ============================================================
        // POST-PROCESSING CONTROL:
        // To enable/disable post-processing or adjust bloom settings:
        //   auto postProc = m_core->GetPostProcessingSystem();
        //   postProc->SetEnabled(true/false);           // Enable/disable post-processing
        //   postProc->SetBloomIntensity(0.0-1.0);      // Adjust bloom intensity
        //   postProc->SetGamma(2.2);                    // Adjust gamma correction
        //   postProc->SetBloomThreshold(1.0);           // Adjust bloom threshold
        // ============================================================
        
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
                    // Debug: Log texture info (only occasionally)
                    static int frameCount = 0;
                    frameCount++;
                    if (frameCount % 60 == 0)
                    {
                        std::cout << "Game mode: Applying post-processing with texture ID: " << colorTexture->id() 
                                  << ", Window: " << activeWindow->GetWidth() << "x" << activeWindow->GetHeight() << std::endl;
                    }
                    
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
        // Delegate to active scene if available
        if (m_activeScene && m_activeScene->IsActive())
        {
            return m_activeScene->CreateGameObject();
        }
        
        // Legacy: Create directly in Core
        auto gameObject = std::make_shared<GameObject>(weak_from_this());
        AddGameObject(gameObject);
        return gameObject;
    }

    void Core::AddGameObject(GameObjectPtr gameObject)
    {
        // Delegate to active scene if available
        if (m_activeScene && m_activeScene->IsActive())
        {
            m_activeScene->AddGameObject(gameObject);
            return;
        }
        
        // Legacy: Add to Core's storage
        m_gameObjectsToAdd.push_back(gameObject);
    }

    void Core::RemoveGameObject(GameObjectPtr gameObject)
    {
        // Delegate to active scene if available
        if (m_activeScene && m_activeScene->IsActive())
        {
            m_activeScene->RemoveGameObject(gameObject);
            return;
        }
        
        // Legacy: Remove from Core's storage
        gameObject->Kill();
    }

    void Core::RemoveDeadGameObjects()
    {
        // Only needed for legacy storage
        if (!m_activeScene || !m_activeScene->IsActive())
        {
            m_gameObjects.erase(
                std::remove_if(m_gameObjects.begin(), m_gameObjects.end(),
                    [](const GameObjectPtr& gameObject) {
                        return !gameObject->IsAlive();
                    }),
                m_gameObjects.end()
            );
        }
    }

    const std::vector<GameObjectPtr>& Core::GetGameObjects() const
    {
        // Return active scene's game objects if available
        if (m_activeScene && m_activeScene->IsActive())
        {
            return m_activeScene->GetGameObjects();
        }
        
        // Legacy: Return Core's storage
        return m_gameObjects;
    }

    void Core::SetActiveScene(ScenePtr scene)
    {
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
            if (m_initialized)
            {
                m_activeScene->Setup();  // Setup the scene
            }
            
            // Start the scene if engine is already started
            if (m_started)
            {
                m_activeScene->Start();
            }
        }
    }
}