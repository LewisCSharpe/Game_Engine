#include "Core.h"
#include "Entity.h"
#include "WindowSystem.h"
#include "RenderSystem.h"
#include "PostProcessingSystem.h"
#include "UISystem.h"
#include "InputManager.h"

#include <algorithm>
#include <SDL2/SDL.h>

namespace ENGINE
{
    Core::Core(const std::string& windowTitle, int width, int height)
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
        Stop();
        std::cout << "Engine Core destroyed" << std::endl;
    }

    std::shared_ptr<Core> Core::Create(const std::string& windowTitle, int width, int height)
    {
        return std::shared_ptr<Core>(new Core(windowTitle, width, height));
    }

    void Core::Initialize()
    {
        if (m_initialized) return;

        std::cout << "=======================================" << std::endl;
        std::cout << "    ENGINE - Initializing Systems" << std::endl;
        std::cout << "=======================================" << std::endl;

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

        // Initialize UI system (pass core for pause/exit functionality)
        m_uiSystem->Initialize(shared_from_this());

        m_initialized = true;
        std::cout << "Engine systems initialized successfully" << std::endl;
    }

    void Core::Start()
    {
        if (m_started) return;

        // Add pending entities
        for (auto& entity : m_entitiesToAdd)
        {
            m_entities.push_back(entity);
        }
        m_entitiesToAdd.clear();

        // Start all entities
        for (auto& entity : m_entities)
        {
            entity->Start();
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
        while (m_running && !m_windowSystem->ShouldClose() && 
               (!m_inputManager || !m_inputManager->GetQuit()))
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
        m_running = false;

        // Cleanup all entities
        for (auto& entity : m_entities)
        {
            entity->OnDestroy();
        }
        m_entities.clear();

        std::cout << "Engine stopped" << std::endl;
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

        // Add pending entities
        for (auto& entity : m_entitiesToAdd)
        {
            m_entities.push_back(entity);
            if (m_started)
            {
                entity->Start();
            }
        }
        m_entitiesToAdd.clear();

        // Skip game logic updates when paused
        if (!m_paused)
        {
            //////////////////////////////REMOVE  TESTING////////////////////////////////////////
            static float rotation = 0.0f;
            rotation += deltaTime * 45.0f; // 45 degrees per second
            for (auto& entity : m_entities)
            {
                auto transform = entity->GetComponent<ENGINE::TransformComponent>();
                if (transform)
                {
                    // Rotate the cube
                    transform->SetRotation(glm::vec3(rotation, rotation * 0.5f, 0.0f));
                }
            }
            //////////////////////////////REMOVE  TESTING////////////////////////////////////////

            // Update all alive entities
            for (auto& entity : m_entities)
            {
                if (entity->IsAlive())
                {
                    entity->Update(deltaTime);
                }
            }
        }

        // Remove dead entities
        RemoveDeadEntities();
    }

    void Core::Draw()
    {
        if (!m_running) return;

        // Step 1: Begin scene rendering to render texture
        m_renderSystem->BeginSceneRender();
        
        // Step 2: Draw all entities to render texture
        m_renderSystem->DrawEntities(m_entities);
        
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

    EntityPtr Core::CreateEntity()
    {
        auto entity = std::make_shared<Entity>(weak_from_this());
        AddEntity(entity);
        return entity;
    }

    void Core::AddEntity(EntityPtr entity)
    {
        m_entitiesToAdd.push_back(entity);
    }

    void Core::RemoveEntity(EntityPtr entity)
    {
        entity->Kill();
    }

    void Core::RemoveDeadEntities()
    {
        m_entities.erase(
            std::remove_if(m_entities.begin(), m_entities.end(),
                [](const EntityPtr& entity) {
                    return !entity->IsAlive();
                }),
            m_entities.end()
        );
    }
}