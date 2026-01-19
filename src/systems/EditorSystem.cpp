#include "EditorSystem.h"
#include "WindowSystem.h"
#include "RenderSystem.h"
#include "InputManager.h"
#include "TransformComponent.h"
#include "UITransformComponent.h"
#include "UIButtonComponent.h"
#include "RenderComponent.h"
#include "CameraComponent.h"
#include "ScriptComponent.h"
#include "RenderTexture.h"
#include "PostProcessingSystem.h"
#include "UISystem.h"
#include "SceneSerializer.h"
#include "EditorScene.h"
#include "SceneManager.h"
#include <imgui.h>
#include <imgui_impl_sdl2.h>
#include <imgui_impl_opengl3.h>
#include <SDL2/SDL.h>
#include <GL/glew.h>
#include <typeinfo>
#include <sstream>
#include <iomanip>
#include <filesystem>

namespace ENGINE
{
    EditorSystem::EditorSystem(CoreWeakPtr core)
        : m_core(core)
        , m_editorCamera(std::make_shared<EditorCamera>())
    {
    }

    EditorSystem::~EditorSystem()
    {
        Shutdown();
    }

    bool EditorSystem::Initialize()
    {
        auto core = m_core.lock();
        if (!core)
        {
            std::cerr << "EditorSystem::Initialize: Core is null" << std::endl;
            return false;
        }

        auto windowSystem = core->GetWindowSystem();
        if (!windowSystem)
        {
            std::cerr << "EditorSystem::Initialize: WindowSystem is null" << std::endl;
            return false;
        }

        // Initialize ImGui for SDL2 and OpenGL3
        SDL_Window* window = windowSystem->GetWindow();
        SDL_GLContext glContext = windowSystem->GetGLContext();
        
        if (!window)
        {
            std::cerr << "EditorSystem::Initialize: SDL_Window is null" << std::endl;
            return false;
        }
        
        if (!glContext)
        {
            std::cerr << "EditorSystem::Initialize: SDL_GLContext is null" << std::endl;
            return false;
        }

        // Ensure OpenGL context is current before initializing ImGui
        if (SDL_GL_MakeCurrent(window, glContext) != 0)
        {
            std::cerr << "EditorSystem::Initialize: Failed to make OpenGL context current: " << SDL_GetError() << std::endl;
            return false;
        }

        // Setup ImGui context
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

        // Setup ImGui style
        ImGui::StyleColorsDark();

        // Initialize ImGui for SDL2 and OpenGL3
        if (!ImGui_ImplSDL2_InitForOpenGL(window, glContext))
        {
            std::cerr << "EditorSystem::Initialize: Failed to initialize ImGui SDL2 backend" << std::endl;
            ImGui::DestroyContext();
            return false;
        }

        if (!ImGui_ImplOpenGL3_Init("#version 330"))
        {
            std::cerr << "EditorSystem::Initialize: Failed to initialize ImGui OpenGL3 backend" << std::endl;
            ImGui_ImplSDL2_Shutdown();
            ImGui::DestroyContext();
            return false;
        }

        // Initialize editor camera
        m_editorCamera->SetAspectRatio(windowSystem->GetAspectRatio());
        m_editorCamera->SetFOV(45.0f);
        m_editorCamera->SetNearFar(0.1f, 100.0f);

        m_initialized = true;
        std::cout << "EditorSystem initialized successfully" << std::endl;
        return true;
    }

    void EditorSystem::Shutdown()
    {
        // Unlock mouse if it was locked
        auto core = m_core.lock();
        if (core)
        {
            auto inputManager = core->GetInputManager();
            if (inputManager)
            {
                inputManager->SetMouseLock(false);
            }
        }
        
        // Cleanup UI render texture
        if (m_uiRenderTexture)
        {
            m_uiRenderTexture->Cleanup();
            m_uiRenderTexture.reset();
        }
        
        // Only shutdown if we were actually initialized
        if (m_initialized)
        {
            // Check if ImGui context exists before shutting down
            ImGuiContext* ctx = ImGui::GetCurrentContext();
            if (ctx != nullptr)
            {
                ImGui_ImplOpenGL3_Shutdown();
                ImGui_ImplSDL2_Shutdown();
                ImGui::DestroyContext();
            }
            m_initialized = false;
        }
    }

    void EditorSystem::Update(float deltaTime)
    {
        if (!m_editorMode)
        {
            // Unlock mouse and reset camera control when not in editor mode
            auto core = m_core.lock();
            if (core)
            {
                auto inputManager = core->GetInputManager();
                if (inputManager)
                {
                    inputManager->SetMouseLock(false);
                }
            }
            m_cameraControlActive = false;
            return;
        }

        // Only handle camera controls in GameObjects mode
        if (m_hierarchyMode == HierarchyMode::UIObjects)
        {
            // Reset camera control state when in UIObjects mode
            if (m_cameraControlActive)
            {
                auto core = m_core.lock();
                if (core)
                {
                    auto inputManager = core->GetInputManager();
                    if (inputManager)
                    {
                        inputManager->SetMouseLock(false);
                    }
                }
                m_cameraControlActive = false;
            }
            
            // Update UIObjects (they handle their own input and transform syncing)
            auto core = m_core.lock();
            if (core)
            {
                // Update all UIObjects to sync transforms
                auto scene = core->GetActiveScene();
                if (scene)
                {
                    const auto& uiObjects = scene->GetUIObjects();
                    for (auto& uiObject : uiObjects)
                    {
                        if (uiObject && uiObject->IsAlive())
                        {
                            uiObject->Update(0.0f);
                        }
                    }
                }
                
                auto uiSystem = core->GetUISystem();
                auto inputManager = core->GetInputManager();
                auto windowSystem = core->GetWindowSystem();
                if (uiSystem && uiSystem->IsInitialized() && inputManager && windowSystem)
                {
                    // Update UI system to handle button interactions
                    uiSystem->Update(inputManager, windowSystem->GetWidth(), windowSystem->GetHeight());
                }
            }
            return;
        }

        auto core = m_core.lock();
        if (!core)
        {
            return;
        }

        auto inputManager = core->GetInputManager();
        if (!inputManager)
        {
            return;
        }

        // Update input state for editor camera
        // Get ImGui IO for mouse/keyboard state (more reliable when ImGui is active)
        ImGuiIO& io = ImGui::GetIO();
        
        // Check right mouse button state from both sources
        // ImGui uses button index 1 for right mouse (0=left, 1=right, 2=middle)
        bool inputManagerRightMouse = inputManager->GetMouseDown(2);
        bool imguiRightMouse = io.MouseDown[1];
        m_rightMouseDown = inputManagerRightMouse || imguiRightMouse;
        
        // Detect if right-click just started this frame
        m_justStartedRightClick = m_rightMouseDown && !m_wasRightMouseDown;
        
        // Handle mouse lock/unlock for camera control
        // Lock mouse when right-clicking on scene view, keep locked until right mouse is released
        // This allows camera rotation to continue even when mouse leaves the scene view window
        bool shouldStartCameraControl = m_sceneViewHovered && m_rightMouseDown && !m_cameraControlActive;
        
        m_justLockedMouse = false;
        if (shouldStartCameraControl)
        {
            // Just started right-clicking on scene view - start camera control session and lock the mouse
            // When SDL_SetRelativeMouseMode is enabled, SDL may generate a mouse motion event
            // based on the current mouse position relative to the window center. This causes
            // the camera to jump if the mouse is not at the center when right-clicked.
            // We'll ignore mouse deltas for a few frames after locking to prevent this.
            m_cameraControlActive = true;
            inputManager->SetMouseLock(true);
            m_justLockedMouse = true;
            m_framesSinceMouseLock = 0;  // Reset frame counter
            
            // Immediately clear mouse deltas to prevent any jump on this frame
            m_mouseDeltaX = 0.0f;
            m_mouseDeltaY = 0.0f;
        }
        else if (!m_rightMouseDown && m_cameraControlActive)
        {
            // Just released right mouse - end camera control session and unlock
            m_cameraControlActive = false;
            inputManager->SetMouseLock(false);
            m_framesSinceMouseLock = 0;  // Reset when unlocked
        }
        else if (m_cameraControlActive)
        {
            // Camera control is active, ensure mouse stays locked and increment frame counter
            inputManager->SetMouseLock(true);
            m_framesSinceMouseLock++;
        }
        
        // Update previous frame's state
        m_wasRightMouseDown = m_rightMouseDown;
        m_wasSceneViewHovered = m_sceneViewHovered;
        
        // Get mouse motion when camera control is active (even if mouse left scene view)
        // This allows camera rotation to continue when mouse reaches window edge or leaves
        if (m_cameraControlActive)
        {
            // Ignore mouse deltas for the first 2-3 frames after right-click starts or mouse is locked
            // This prevents the camera from jumping when right-click is first pressed or when
            // SDL_SetRelativeMouseMode causes an initial mouse position change (which happens
            // regardless of where the mouse is on the panel when locked - the mouse position
            // relative to window center causes different delta values)
            if (m_justStartedRightClick || m_justLockedMouse || m_framesSinceMouseLock <= 2)
            {
                // Don't read mouse motion at all during these frames to prevent camera jump
                m_mouseDeltaX = 0.0f;
                m_mouseDeltaY = 0.0f;
            }
            else
            {
                // Read mouse motion normally after the initial frames have passed
                auto mouseMotion = inputManager->GetMouseXY();
                m_mouseDeltaX = static_cast<float>(mouseMotion.x);
                m_mouseDeltaY = static_cast<float>(mouseMotion.y);
                
                // If InputManager didn't see motion, try ImGui's mouse delta as fallback
                // ImGui's MouseDelta is more reliable when ImGui is capturing input
                if (m_mouseDeltaX == 0.0f && m_mouseDeltaY == 0.0f && (io.MouseDelta.x != 0.0f || io.MouseDelta.y != 0.0f))
                {
                    m_mouseDeltaX = io.MouseDelta.x;
                    m_mouseDeltaY = io.MouseDelta.y;
                }
            }
        }
        else
        {
            m_mouseDeltaX = 0.0f;
            m_mouseDeltaY = 0.0f;
        }

        // Get keyboard state (when camera control is active, even if mouse left scene view)
        bool wPressed = false;
        bool aPressed = false;
        bool sPressed = false;
        bool dPressed = false;
        bool qPressed = false;
        bool ePressed = false;

        if (m_cameraControlActive)
        {
            // Try InputManager first
            wPressed = inputManager->GetKeyDown("W");
            aPressed = inputManager->GetKeyDown("A");
            sPressed = inputManager->GetKeyDown("S");
            dPressed = inputManager->GetKeyDown("D");
            qPressed = inputManager->GetKeyDown("Q");
            ePressed = inputManager->GetKeyDown("E");
            
            // Fallback to SDL keyboard state directly (most reliable)
            // This works even if InputManager didn't see the keys
            const Uint8* keyboardState = SDL_GetKeyboardState(nullptr);
            if (!wPressed) wPressed = keyboardState[SDL_SCANCODE_W] != 0;
            if (!aPressed) aPressed = keyboardState[SDL_SCANCODE_A] != 0;
            if (!sPressed) sPressed = keyboardState[SDL_SCANCODE_S] != 0;
            if (!dPressed) dPressed = keyboardState[SDL_SCANCODE_D] != 0;
            if (!qPressed) qPressed = keyboardState[SDL_SCANCODE_Q] != 0;
            if (!ePressed) ePressed = keyboardState[SDL_SCANCODE_E] != 0;
        }

        // Update editor camera (when camera control is active, even if mouse left scene view)
        // Camera movement and rotation only work when right mouse button is held
        if (m_cameraControlActive)
        {
            m_editorCamera->Update(deltaTime, m_rightMouseDown, m_mouseDeltaX, m_mouseDeltaY,
                                    wPressed, aPressed, sPressed, dPressed, qPressed, ePressed);
        }
    }

    void EditorSystem::Render()
    {
        if (!m_editorMode)
        {
            return;
        }

        auto core = m_core.lock();
        if (!core)
        {
            return;
        }

        // Start ImGui frame
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplSDL2_NewFrame();
        ImGui::NewFrame();
        
        // Note: WantCaptureMouse/Keyboard are OUTPUT flags set by ImGui
        // We can't directly prevent ImGui from capturing, but we can check these flags
        // and use input for camera control when ImGui doesn't want it

        // Create main window for editor panels
        // Note: Docking is not available in this ImGui version, so we'll use regular windows
        ImGuiViewport* viewport = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(viewport->Pos);
        ImGui::SetNextWindowSize(viewport->Size);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
        ImGuiWindowFlags window_flags = ImGuiWindowFlags_MenuBar
            | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize
            | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus;

        ImGui::Begin("Editor", nullptr, window_flags);
        ImGui::PopStyleVar(2);

        RenderMenuBar();
        
        // Layout panels side by side
        float hierarchyWidth = 250.0f;
        float inspectorWidth = 300.0f;
        float sceneViewWidth = ImGui::GetContentRegionAvail().x - hierarchyWidth - inspectorWidth;
        
        // Hierarchy panel (left)
        ImGui::BeginChild("HierarchyPanel", ImVec2(hierarchyWidth, 0), true);
        RenderHierarchy();
        ImGui::EndChild();
        
        ImGui::SameLine();
        
        // Scene view (middle)
        ImGui::BeginChild("SceneViewPanel", ImVec2(sceneViewWidth, 0), true);
        RenderSceneView();
        ImGui::EndChild();
        
        ImGui::SameLine();
        
        // Inspector panel (right)
        ImGui::BeginChild("InspectorPanel", ImVec2(inspectorWidth, 0), true);
        RenderInspector();
        ImGui::EndChild();

        ImGui::End();

        // Handle file dialogs
        if (m_showOpenSceneDialog)
        {
            ImGui::OpenPopup("Open Scene");
            m_showOpenSceneDialog = false;
        }
        if (ImGui::BeginPopupModal("Open Scene", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
        {
            ImGui::InputText("Scene File Path", m_fileDialogBuffer, sizeof(m_fileDialogBuffer));
            if (ImGui::Button("Open"))
            {
                auto core = m_core.lock();
                if (core)
                {
                    auto scene = SceneSerializer::DeserializeScene(m_fileDialogBuffer, core->GetWeakCore());
                    if (scene)
                    {
                        core->SetActiveScene(scene);
                        m_currentSceneFilePath = m_fileDialogBuffer;
                        std::cout << "Scene opened: " << m_fileDialogBuffer << std::endl;
                    }
                    ImGui::CloseCurrentPopup();
                }
            }
            ImGui::SameLine();
            if (ImGui::Button("Cancel"))
            {
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }

        if (m_showSaveSceneDialog)
        {
            ImGui::OpenPopup("Save Scene");
            m_showSaveSceneDialog = false;
        }
        if (ImGui::BeginPopupModal("Save Scene", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
        {
            ImGui::InputText("Scene File Path", m_fileDialogBuffer, sizeof(m_fileDialogBuffer));
            if (ImGui::Button("Save"))
            {
                auto core = m_core.lock();
                if (core)
                {
                    auto scene = core->GetActiveScene();
                    if (scene)
                    {
                        if (SceneSerializer::SerializeScene(scene, m_fileDialogBuffer))
                        {
                            m_currentSceneFilePath = m_fileDialogBuffer;
                            std::cout << "Scene saved: " << m_fileDialogBuffer << std::endl;
                        }
                    }
                }
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            if (ImGui::Button("Cancel"))
            {
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }

        if (m_showSaveSceneAsDialog)
        {
            ImGui::OpenPopup("Save Scene As");
            m_showSaveSceneAsDialog = false;
        }
        if (ImGui::BeginPopupModal("Save Scene As", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
        {
            ImGui::InputText("Scene File Path", m_fileDialogBuffer, sizeof(m_fileDialogBuffer));
            if (ImGui::Button("Save"))
            {
                auto core = m_core.lock();
                if (core)
                {
                    auto scene = core->GetActiveScene();
                    if (scene)
                    {
                        if (SceneSerializer::SerializeScene(scene, m_fileDialogBuffer))
                        {
                            m_currentSceneFilePath = m_fileDialogBuffer;
                            std::cout << "Scene saved as: " << m_fileDialogBuffer << std::endl;
                        }
                    }
                }
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            if (ImGui::Button("Cancel"))
            {
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }

        // Render ImGui
        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    }

    void EditorSystem::RenderMenuBar()
    {
        if (ImGui::BeginMenuBar())
        {
            // Debug: Check if menu bar is rendering
            // (This will help us verify the menu bar is actually being drawn)
            if (ImGui::BeginMenu("File"))
            {
                if (ImGui::MenuItem("New Scene"))
                {
                    auto core = m_core.lock();
                    if (core)
                    {
                        // Create empty EditorScene
                        auto newScene = std::make_shared<EditorScene>(core->GetWeakCore(), "");
                        core->SetActiveScene(newScene);
                        newScene->Setup();  // Setup will be empty for new scene
                        m_currentSceneFilePath = "";
                        std::cout << "New Scene created" << std::endl;
                    }
                }
                if (ImGui::MenuItem("Open Scene"))
                {
                    m_showOpenSceneDialog = true;
                    strncpy_s(m_fileDialogBuffer, "assets/scenes/", sizeof(m_fileDialogBuffer) - 1);
                    m_fileDialogBuffer[sizeof(m_fileDialogBuffer) - 1] = '\0';
                }
                if (ImGui::MenuItem("Save Scene"))
                {
                    auto core = m_core.lock();
                    if (core)
                    {
                        auto scene = core->GetActiveScene();
                        if (scene)
                        {
                            if (m_currentSceneFilePath.empty())
                            {
                                m_showSaveSceneDialog = true;
                                strncpy_s(m_fileDialogBuffer, "assets/scenes/", sizeof(m_fileDialogBuffer) - 1);
                                m_fileDialogBuffer[sizeof(m_fileDialogBuffer) - 1] = '\0';
                            }
                            else
                            {
                                // Save to current filepath
                                if (SceneSerializer::SerializeScene(scene, m_currentSceneFilePath))
                                {
                                    std::cout << "Scene saved: " << m_currentSceneFilePath << std::endl;
                                }
                            }
                        }
                    }
                }
                if (ImGui::MenuItem("Save Scene As"))
                {
                    m_showSaveSceneAsDialog = true;
                    strncpy_s(m_fileDialogBuffer, m_currentSceneFilePath.empty() ? "assets/scenes/" : m_currentSceneFilePath.c_str(), sizeof(m_fileDialogBuffer) - 1);
                    m_fileDialogBuffer[sizeof(m_fileDialogBuffer) - 1] = '\0';
                }
                ImGui::Separator();
                if (ImGui::MenuItem("Exit"))
                {
                    auto core = m_core.lock();
                    if (core)
                    {
                        core->Stop();
                    }
                }
                ImGui::EndMenu();
            }

            if (ImGui::BeginMenu("Engine"))
            {
                // Placeholder menu items
                if (ImGui::MenuItem("Settings"))
                {
                    // TODO: Implement
                }
                ImGui::EndMenu();
            }

            if (ImGui::BeginMenu("Settings"))
            {
                // Placeholder menu items
                if (ImGui::MenuItem("Editor Settings"))
                {
                    // TODO: Implement
                }
                ImGui::EndMenu();
            }

            // Rendering menu - post-processing preview
            if (ImGui::BeginMenu("Rendering"))
            {
                if (ImGui::MenuItem("View PostProcessing", nullptr, &m_viewPostProcessing))
                {
                    // Toggle handled by ImGui::MenuItem with bool pointer
                }
                ImGui::EndMenu();
            }

            // Play/Run menu - switch to game mode
            if (ImGui::BeginMenu("Play"))
            {
                if (ImGui::MenuItem("Run"))
                {
                    m_requestRunGame = true;
                    std::cout << "Run button clicked - requesting game mode switch..." << std::endl;
                }
                ImGui::EndMenu();
            }

            // Alternative: Direct button in menu bar (right-aligned)
            ImGui::SameLine(ImGui::GetWindowWidth() - 100);  // Position near right edge
            if (ImGui::Button("Run Game"))
            {
                m_requestRunGame = true;
                std::cout << "Run Game button clicked - requesting game mode switch..." << std::endl;
            }

            ImGui::EndMenuBar();
        }
    }

    void EditorSystem::RenderHierarchy()
    {
        // Title bar with mode switching buttons
        ImGui::Text("Hierarchy");
        ImGui::SameLine(ImGui::GetContentRegionAvail().x - 200.0f);
        
        // Mode switching buttons
        if (ImGui::Button("GameObjects", ImVec2(95.0f, 0.0f)))
        {
            m_hierarchyMode = HierarchyMode::GameObjects;
            m_selectedUIObject.reset();
        }
        ImGui::SameLine();
        if (ImGui::Button("UIObjects", ImVec2(95.0f, 0.0f)))
        {
            m_hierarchyMode = HierarchyMode::UIObjects;
            m_selectedGameObject.reset();
        }
        
        ImGui::Separator();

        auto core = m_core.lock();
        if (core)
        {
            auto scene = core->GetActiveScene();
            if (scene)
            {
                if (m_hierarchyMode == HierarchyMode::GameObjects)
                {
                    const auto& gameObjects = scene->GetGameObjects();
                    
                    for (const auto& gameObject : gameObjects)
                    {
                        if (!gameObject->IsAlive())
                        {
                            continue;
                        }

                        // Use GameObject name
                        std::string label = gameObject->GetName();

                        // Check if this GameObject is selected
                        bool isSelected = (m_selectedGameObject.get() == gameObject.get());
                        
                        if (ImGui::Selectable(label.c_str(), isSelected))
                        {
                            m_selectedGameObject = gameObject;
                            m_selectedUIObject.reset();
                        }
                    }

                    // Add "Create GameObject" button at bottom
                    ImGui::Separator();
                    if (ImGui::Button("Create GameObject", ImVec2(-1, 0)))
                    {
                        auto core = m_core.lock();
                        if (core)
                        {
                            auto scene = core->GetActiveScene();
                            if (scene)
                            {
                                auto newGameObject = scene->CreateGameObject();
                                // Name will be auto-generated in GameObject constructor
                                m_selectedGameObject = newGameObject;
                                m_selectedUIObject.reset();
                            }
                        }
                    }
                }
                else // UIObjects mode
                {
                    const auto& uiObjects = scene->GetUIObjects();
                    
                    for (const auto& uiObject : uiObjects)
                    {
                        if (!uiObject || !uiObject->IsAlive())
                        {
                            continue;
                        }

                        // Use UIObject name
                        std::string label = uiObject->GetName();

                        // Check if this UIObject is selected
                        bool isSelected = (m_selectedUIObject.get() == uiObject.get());
                        
                        if (ImGui::Selectable(label.c_str(), isSelected))
                        {
                            m_selectedUIObject = uiObject;
                            m_selectedGameObject.reset();
                        }
                    }
                    
                    // Add "Create UIObject" button at bottom
                    ImGui::Separator();
                    if (ImGui::Button("Create UIObject", ImVec2(-1, 0)))
                    {
                        auto core = m_core.lock();
                        if (core)
                        {
                            auto scene = core->GetActiveScene();
                            if (scene)
                            {
                                auto newUIObject = scene->CreateUIObject();
                                // Name will be auto-generated in UIObject constructor
                                m_selectedUIObject = newUIObject;
                                m_selectedGameObject.reset();
                            }
                        }
                    }
                }
            }
        }
    }

    void EditorSystem::RenderSceneView()
    {
        auto core = m_core.lock();
        if (!core)
        {
            return;
        }

        auto renderSystem = core->GetRenderSystem();
        if (!renderSystem)
        {
            return;
        }

        // Get scene view size
        ImVec2 viewportSize = ImGui::GetContentRegionAvail();
        int viewportWidth = static_cast<int>(viewportSize.x);
        int viewportHeight = static_cast<int>(viewportSize.y);

        // Update scene view focus/hover state
        m_sceneViewFocused = ImGui::IsWindowFocused();
        // Note: m_sceneViewHovered is set later when we check the invisible button

        // Update render texture and editor camera aspect ratio if viewport size changed
        if (viewportWidth > 0 && viewportHeight > 0 && 
            (viewportWidth != m_sceneViewWidth || viewportHeight != m_sceneViewHeight))
        {
            m_sceneViewWidth = viewportWidth;
            m_sceneViewHeight = viewportHeight;
            float aspect = static_cast<float>(viewportWidth) / static_cast<float>(viewportHeight);
            m_editorCamera->SetAspectRatio(aspect);
            
            // Resize render texture to match scene view size for better quality
            renderSystem->ResizeRenderTexture(viewportWidth, viewportHeight);
            
            // Note: UIObject positions are scaled during rendering, so no need to update stored positions here
            // Post-processed texture resizing is handled in Core::Draw() when post-processing is applied
        }

        // Determine which texture to display (post-processed or raw)
        auto postProcessingSystem = core->GetPostProcessingSystem();
        bool usePostProcessed = m_viewPostProcessing && 
                                postProcessingSystem && 
                                postProcessingSystem->IsEnabled() &&
                                m_postProcessedTexture && 
                                m_postProcessedTexture->IsValid();

        // Get render texture from render system or use post-processed texture
        std::shared_ptr<Texture> colorTexture;
        int textureWidth = 0;
        int textureHeight = 0;
        
        if (usePostProcessed)
        {
            colorTexture = m_postProcessedTexture->GetColorTexture();
            textureWidth = m_postProcessedTexture->GetWidth();
            textureHeight = m_postProcessedTexture->GetHeight();
        }
        else
        {
            auto renderTexture = renderSystem->GetRenderTexture();
            if (renderTexture && renderTexture->IsValid())
            {
                colorTexture = renderTexture->GetColorTexture();
                textureWidth = renderTexture->GetWidth();
                textureHeight = renderTexture->GetHeight();
            }
        }

        // Render based on hierarchy mode
        if (m_hierarchyMode == HierarchyMode::UIObjects)
        {
            // Render UIObjects to a render texture, then display it in the view window
            // This ensures proper positioning and scaling relative to the view window
            
            // Create or resize UI render texture if needed
            if (viewportWidth > 0 && viewportHeight > 0)
            {
                bool needsCreate = !m_uiRenderTexture || !m_uiRenderTexture->IsValid();
                bool needsResize = !needsCreate && 
                                 (m_uiRenderTexture->GetWidth() != viewportWidth ||
                                  m_uiRenderTexture->GetHeight() != viewportHeight);
                
                if (needsCreate)
                {
                    m_uiRenderTexture = std::make_shared<RenderTexture>();
                    if (!m_uiRenderTexture->Create(viewportWidth, viewportHeight))
                    {
                        std::cerr << "EditorSystem: Failed to create UI render texture!" << std::endl;
                        ImGui::Text("Failed to create UI render texture");
                        return;
                    }
                }
                else if (needsResize)
                {
                    m_uiRenderTexture->Resize(viewportWidth, viewportHeight);
                }
            }
            
            // Render UIObjects to render texture
            auto uiSystem = core->GetUISystem();
            if (uiSystem && uiSystem->IsInitialized() && m_uiRenderTexture && m_uiRenderTexture->IsValid())
            {
                // Bind UI render texture
                m_uiRenderTexture->Bind();
                glViewport(0, 0, viewportWidth, viewportHeight);
                
                // Clear with dark background
                glClearColor(0.2f, 0.2f, 0.2f, 1.0f);
                glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
                
                // Calculate scale factor from game window to view window
                auto windowSystem = core->GetWindowSystem();
                float scaleX = 1.0f;
                float scaleY = 1.0f;
                if (windowSystem)
                {
                    int gameWindowWidth = windowSystem->GetWidth();
                    int gameWindowHeight = windowSystem->GetHeight();
                    if (gameWindowWidth > 0 && gameWindowHeight > 0)
                    {
                        scaleX = static_cast<float>(viewportWidth) / static_cast<float>(gameWindowWidth);
                        scaleY = static_cast<float>(viewportHeight) / static_cast<float>(gameWindowHeight);
                    }
                }
                
                // Update UIObject positions for view window before rendering
                // This ensures positions update appropriately when view window resizes
                auto scene = core->GetActiveScene();
                if (scene)
                {
                    const auto& uiObjects = scene->GetUIObjects();
                    for (auto& uiObject : uiObjects)
                    {
                        if (!uiObject || !uiObject->IsAlive())
                        {
                            continue;
                        }
                        
                        auto transform = uiObject->GetComponent<UITransformComponent>();
                        auto buttonComponent = uiObject->GetComponent<UIButtonComponent>();
                        if (transform && buttonComponent)
                        {
                            const std::string& text = buttonComponent->GetText();
                            // Update exit button position based on view window size
                            if (text == "Exit")
                            {
                                float padding = 20.0f;
                                glm::vec2 buttonSize = transform->GetSize();
                                // Calculate position in view window space (not scaled from game window)
                                transform->SetPosition(glm::vec2(
                                    viewportWidth - buttonSize.x - padding,
                                    padding
                                ));
                            }
                        }
                    }
                }
                
                // Set up rendering state for UI
                uiSystem->BeginRender();
                
                // Render UIObjects - positions are already in view window space, so no scaling needed
                uiSystem->Render(viewportWidth, viewportHeight);
                
                // End rendering state
                uiSystem->EndRender();
                
                // Restore original positions after rendering
                if (scene)
                {
                    const auto& uiObjects = scene->GetUIObjects();
                    for (auto& uiObject : uiObjects)
                    {
                        if (!uiObject || !uiObject->IsAlive())
                        {
                            continue;
                        }
                        
                        auto transform = uiObject->GetComponent<UITransformComponent>();
                        auto buttonComponent = uiObject->GetComponent<UIButtonComponent>();
                        if (transform && buttonComponent)
                        {
                            const std::string& text = buttonComponent->GetText();
                            if (text == "Exit")
                            {
                                // Restore position based on game window size
                                if (windowSystem)
                                {
                                    float padding = 20.0f;
                                    int gameWindowWidth = windowSystem->GetWidth();
                                    glm::vec2 buttonSize = transform->GetSize();
                                    transform->SetPosition(glm::vec2(
                                        gameWindowWidth - buttonSize.x - padding,
                                        padding
                                    ));
                                }
                            }
                        }
                    }
                }
                
                // Unbind render texture
                m_uiRenderTexture->Unbind();
                
                // Restore viewport (ImGui will set its own viewport)
                if (windowSystem)
                {
                    glViewport(0, 0, windowSystem->GetWidth(), windowSystem->GetHeight());
                }
                
                // Display the render texture in ImGui at full size
                auto colorTexture = m_uiRenderTexture->GetColorTexture();
                if (colorTexture && colorTexture->id() != 0)
                {
                    // Display at full viewport size (no aspect ratio scaling for UI)
                    // UI should fill the view window
                    ImVec2 displaySize = viewportSize;
                    
                    // Display the UI render texture
                    // ImGui uses (0,1) to (1,0) for texture coordinates (flipped Y)
                    ImGui::Image((void*)(intptr_t)colorTexture->id(), displaySize, ImVec2(0, 1), ImVec2(1, 0));
                }
            }
            else
            {
                if (!uiSystem || !uiSystem->IsInitialized())
                {
                    ImGui::Text("UISystem not initialized");
                }
                else
                {
                    ImGui::Text("UI render texture not available");
                }
            }
        }
        else // GameObjects mode
        {
            // Render 3D scene
            if (colorTexture)
            {
                if (colorTexture && textureWidth > 0 && textureHeight > 0)
                {
                    // Calculate aspect ratio of render texture
                    float textureAspect = static_cast<float>(textureWidth) / static_cast<float>(textureHeight);
                    
                    // Calculate display size maintaining aspect ratio
                    float viewportAspect = viewportSize.x / viewportSize.y;
                    ImVec2 displaySize;
                    
                    if (viewportAspect > textureAspect)
                    {
                        // Viewport is wider - fit to height
                        displaySize.y = viewportSize.y;
                        displaySize.x = viewportSize.y * textureAspect;
                    }
                    else
                    {
                        // Viewport is taller - fit to width
                        displaySize.x = viewportSize.x;
                        displaySize.y = viewportSize.x / textureAspect;
                    }
                    
                    // Center the image
                    float offsetX = (viewportSize.x - displaySize.x) * 0.5f;
                    float offsetY = (viewportSize.y - displaySize.y) * 0.5f;
                    
                    if (offsetX > 0.0f)
                    {
                        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + offsetX);
                    }
                    if (offsetY > 0.0f)
                    {
                        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + offsetY);
                    }
                    
                    // Store cursor position before creating widgets
                    ImVec2 imageStartPos = ImGui::GetCursorPos();
                    
                    // Create an invisible button to detect hover
                    // This button will be overlapped by the image below, but still detects hover
                    ImGui::InvisibleButton("##SceneViewCameraControl", displaySize);
                    bool imageHovered = ImGui::IsItemHovered();
                    bool rightMouseDownOnImage = ImGui::IsMouseDown(1) && imageHovered;
                    
                    // Draw the image at the same position (overlapping the invisible button)
                    ImGui::SetCursorPos(imageStartPos);
                    ImGui::Image((void*)(intptr_t)colorTexture->id(), displaySize, ImVec2(0, 1), ImVec2(1, 0));
                    
                    // Also check if the Image widget itself is hovered (as fallback)
                    bool imageWidgetHovered = ImGui::IsItemHovered();
                    
                    // Update hover state - check if mouse is over the image
                    // We'll check right mouse state separately in Update() to avoid frame delay issues
                    m_sceneViewHovered = imageHovered || imageWidgetHovered;
                }
            }
            else
            {
                // Fallback: show placeholder
                ImGui::Text("Scene view not available");
            }
        }
    }


    void EditorSystem::RenderTransformInspector(std::shared_ptr<TransformComponent> transform)
    {
        if (!transform)
        {
            return;
        }

        ImGui::Text("Transform");

        // Position
        glm::vec3 position = transform->GetPosition();
        float pos[3] = { position.x, position.y, position.z };
        if (ImGui::DragFloat3("Position", pos, 0.1f))
        {
            transform->SetPosition(glm::vec3(pos[0], pos[1], pos[2]));
        }

        // Rotation
        glm::vec3 rotation = transform->GetRotation();
        float rot[3] = { rotation.x, rotation.y, rotation.z };
        if (ImGui::DragFloat3("Rotation", rot, 1.0f))
        {
            transform->SetRotation(glm::vec3(rot[0], rot[1], rot[2]));
        }

        // Scale (read-only for now, but can be added)
        glm::vec3 scale = transform->GetScale();
        ImGui::Text("Scale: %.2f, %.2f, %.2f", scale.x, scale.y, scale.z);
    }

    void EditorSystem::RenderInspector()
    {
        if (m_hierarchyMode == HierarchyMode::GameObjects)
        {
            if (m_selectedGameObject)
            {
                // Name editing at top
                ImGui::Text("Name:");
                char nameBuffer[256];
                strncpy_s(nameBuffer, m_selectedGameObject->GetName().c_str(), sizeof(nameBuffer) - 1);
                nameBuffer[sizeof(nameBuffer) - 1] = '\0';
                if (ImGui::InputText("##GameObjectName", nameBuffer, sizeof(nameBuffer)))
                {
                    m_selectedGameObject->SetName(std::string(nameBuffer));
                }
                ImGui::Separator();

                // Render component list
                RenderComponentList(m_selectedGameObject);
            }
            else
            {
                ImGui::Text("No GameObject selected");
            }
        }
        else // UIObjects mode
        {
            if (m_selectedUIObject)
            {
                // Render UI component list
                RenderUIComponentList(m_selectedUIObject);
            }
            else
            {
                ImGui::Text("No UIObject selected");
            }
        }
    }

    void EditorSystem::RenderComponentList(GameObjectPtr gameObject)
    {
        if (!gameObject)
        {
            return;
        }

        // Get all components from the GameObject
        // Since GameObject doesn't expose component iteration directly,
        // we'll check for known component types

        // Transform Component (fully implemented)
        auto transform = gameObject->GetComponent<TransformComponent>();
        if (transform)
        {
            if (ImGui::CollapsingHeader("Transform", ImGuiTreeNodeFlags_DefaultOpen))
            {
                RenderTransformInspector(transform);
            }
        }

        // Render Component (display only)
        auto render = gameObject->GetComponent<RenderComponent>();
        if (render)
        {
            if (ImGui::CollapsingHeader("Render Component"))
            {
                ImGui::Text("Render Component");
                // Display-only for now
            }
        }

        // Camera Component (display only)
        auto camera = gameObject->GetComponent<CameraComponent>();
        if (camera)
        {
            if (ImGui::CollapsingHeader("Camera Component"))
            {
                ImGui::Text("Camera Component");
                // Display-only for now
            }
        }

        // Script Component
        auto script = gameObject->GetComponent<ScriptComponent>();
        if (script)
        {
            if (ImGui::CollapsingHeader("Script Component"))
            {
                ImGui::Text("Script Type:");
                char scriptTypeBuffer[256];
                strncpy_s(scriptTypeBuffer, script->GetScriptTypeName().c_str(), sizeof(scriptTypeBuffer) - 1);
                scriptTypeBuffer[sizeof(scriptTypeBuffer) - 1] = '\0';
                if (ImGui::InputText("##ScriptType", scriptTypeBuffer, sizeof(scriptTypeBuffer)))
                {
                    script->SetScriptTypeName(std::string(scriptTypeBuffer));
                }
            }
        }

        // Note: For other component types, we would need to iterate through
        // the GameObject's internal component map, which isn't exposed.
        // For now, we check known types explicitly.
    }

    std::string EditorSystem::GetComponentTypeName(ComponentPtr component) const
    {
        if (!component)
        {
            return "Unknown";
        }

        // Use typeid to get component type name
        const char* typeName = typeid(*component).name();
        
        // On MSVC, typeid returns decorated names, so we might want to clean them up
        // For now, just return as-is
        return std::string(typeName);
    }

    void EditorSystem::RenderUITransformInspector(std::shared_ptr<UITransformComponent> transform)
    {
        if (!transform)
        {
            return;
        }

        ImGui::Text("UITransform");

        // Position
        glm::vec2 position = transform->GetPosition();
        float pos[2] = { position.x, position.y };
        if (ImGui::DragFloat2("Position", pos, 1.0f))
        {
            transform->SetPosition(glm::vec2(pos[0], pos[1]));
        }

        // Size
        glm::vec2 size = transform->GetSize();
        float sizeArr[2] = { size.x, size.y };
        if (ImGui::DragFloat2("Size", sizeArr, 1.0f))
        {
            transform->SetSize(glm::vec2(sizeArr[0], sizeArr[1]));
        }
    }

    void EditorSystem::RenderUIButtonInspector(std::shared_ptr<UIButtonComponent> button)
    {
        if (!button)
        {
            return;
        }

        ImGui::Text("UIButton");

        // Text
        std::string text = button->GetText();
        char textBuffer[256];
        strncpy_s(textBuffer, text.c_str(), sizeof(textBuffer) - 1);
        textBuffer[sizeof(textBuffer) - 1] = '\0';
        if (ImGui::InputText("Text", textBuffer, sizeof(textBuffer)))
        {
            button->SetText(std::string(textBuffer));
        }

        // Font size
        unsigned int fontSize = button->GetFontSize();
        int fontSizeInt = static_cast<int>(fontSize);
        if (ImGui::InputInt("Font Size", &fontSizeInt))
        {
            if (fontSizeInt >= 0)
            {
                button->SetFontSize(static_cast<unsigned int>(fontSizeInt));
            }
        }

        // Colors - get from GUIButton
        auto guiButton = button->GetGUIButton();
        if (guiButton)
        {
            // Note: GUIButton doesn't expose getters for colors, so we can't display them
            // But we can still allow setting them
            ImGui::Text("Colors:");
            ImGui::Text("(Use SetColor methods in code to change colors)");
        }
    }

    void EditorSystem::RenderUIComponentList(UIObjectPtr uiObject)
    {
        if (!uiObject)
        {
            return;
        }

        // UITransform Component (fully implemented)
        auto transform = uiObject->GetComponent<UITransformComponent>();
        if (transform)
        {
            if (ImGui::CollapsingHeader("UITransform", ImGuiTreeNodeFlags_DefaultOpen))
            {
                RenderUITransformInspector(transform);
            }
        }

        // UIButton Component (display and edit)
        auto button = uiObject->GetComponent<UIButtonComponent>();
        if (button)
        {
            if (ImGui::CollapsingHeader("UIButton Component"))
            {
                RenderUIButtonInspector(button);
            }
        }

        // Note: For other component types, we would need to iterate through
        // the UIObject's internal component map, which isn't exposed.
        // For now, we check known types explicitly.
    }
}
