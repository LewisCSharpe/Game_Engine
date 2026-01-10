#include "Core.h"
#include "GameObject.h"
#include "Scene.h"
#include "ResourceLoader.h"
#include "ResourceManager.h"
#include "WindowSystem.h"
#include "RenderSystem.h"
#include "PostProcessingSystem.h"
#include "UISystem.h"
#include "InputManager.h"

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
    }

    Core::~Core()
    {
        // Stop should have already been called explicitly
        // Only call if somehow it hasn't been stopped yet (safety check)
        if (m_running)
        {
            Stop();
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

        // Load resources before initializing systems
        std::cout << "\n=== Preloading Resources ===" << std::endl;
        auto& resourceLoader = ResourceLoader::GetInstance();
        resourceLoader.LoadAllResources(m_resourcePath);

        // Show what was loaded (optional)
        auto& resourceManager = ResourceManager::GetInstance();
        resourceManager.PrintResourceList();

        // Initialize window system
        if (!m_windowSystem->Initialize())
        {
            throw std::runtime_error("Failed to initialize window system!");
        }

        // Initialize render system with window dimensions
        int width = m_windowSystem->GetWidth();
        int height = m_windowSystem->GetHeight();
        m_renderSystem->Initialize(width, height);

        // Initialize post-processing system
        m_postProcessingSystem->Initialize(width, height);

        // Initialize UI system (pass core as weak_ptr to break circular reference)
        m_uiSystem->Initialize(weak_from_this());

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
        while (m_running && !m_windowSystem->ShouldClose() && (!m_inputManager || !m_inputManager->GetQuit()))
        {
            // Calculate delta time
            CalculateDeltaTime();

            // Process window events
            ProcessEvents();

            // Update game logic
            Update(m_deltaTime);

            // Render frame
            Draw();

            // Swap buffers
            m_windowSystem->SwapBuffers();

            // capping framerate TODO
        }

        std::cout << "Engine main loop ended" << std::endl;
    }

    void Core::Stop()
    {
        if (m_running)
        {
            m_running = false;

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

    void Core::ProcessEvents()
    {
        // Store previous window size
        static int prevWidth = m_windowSystem->GetWidth();
        static int prevHeight = m_windowSystem->GetHeight();

        // IMPORTANT: Poll input events FIRST before WindowSystem consumes them
        // InputManager needs to see mouse/keyboard events
        if (m_inputManager)
        {
            m_inputManager->PollEvents();
        }

        // Then handle window events (resize, close, etc.)
        // WindowSystem checks window state directly since InputManager consumed the events
        m_windowSystem->HandleEvents();

        // Check if window was resized
        int currentWidth = m_windowSystem->GetWidth();
        int currentHeight = m_windowSystem->GetHeight();
        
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

    void Core::Draw()
    {
        if (!m_running) return;

        // Step 1: Begin scene rendering to render texture
        m_renderSystem->BeginSceneRender();
        
        // Step 2: Draw all game objects to render texture
        // Use active scene's game objects if available, otherwise use legacy storage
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
        auto renderTexture = m_renderSystem->GetRenderTexture();
        if (renderTexture && renderTexture->IsValid())
        {
            // Bind default framebuffer for post-processing output
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            glViewport(0, 0, m_windowSystem->GetWidth(), m_windowSystem->GetHeight());
            
            // Clear default framebuffer
            m_windowSystem->Clear(0.0f, 0.0f, 0.0f, 1.0f);
            
            // Apply bloom post-processing (if initialized)
            // This will apply bloom if enabled, or just render the scene texture if disabled
            if (m_postProcessingSystem)
            {
                m_postProcessingSystem->ApplyBloom(renderTexture->GetColorTexture());
            }
            else
            {
                // Fallback: just render the scene texture directly using PostProcessing shader
                // This is a simple pass-through if post-processing isn't available
                std::cerr << "Warning: Post-processing system not available, rendering without effects" << std::endl;
            }
        }

        // Step 5: Update UI (handle input)
        if (m_inputManager)
        {
            m_uiSystem->Update(m_inputManager, m_windowSystem->GetWidth(), m_windowSystem->GetHeight());
        }

        // Step 6: Render UI on top
        m_uiSystem->BeginRender();
        m_uiSystem->Render(m_windowSystem->GetWidth(), m_windowSystem->GetHeight());
        m_uiSystem->EndRender();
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