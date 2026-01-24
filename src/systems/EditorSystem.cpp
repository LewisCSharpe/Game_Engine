#include "EditorSystem.h"
#include "WindowSystem.h"
#include "RenderSystem.h"
#include "InputManager.h"
#include "TransformComponent.h"
#include "UITransformComponent.h"
#include "UIButtonComponent.h"
#include "UITextComponent.h"
#include "RenderComponent.h"
#include "Texture.h"
#include "CameraComponent.h"
#include "ScriptComponent.h"
#include "BoxColliderComponent.h"
#include "RigidbodyComponent.h"
#include "PlayerControllerComponent.h"
#include "InputComponent.h"
#include "ShaderUniformComponent.h"
#include "PointLightComponent.h"
#include "AudioSourceComponent.h"
#include "AudioListenerComponent.h"
#include "RenderTexture.h"
#include "PostProcessingSystem.h"
#include "UISystem.h"
#include "SceneSerializer.h"
#include "EditorScene.h"
#include "SceneManager.h"
#include "ResourceManager.h"
#include "ScriptRegistry.h"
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
        bool shiftPressed = false;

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
            
            // Check for Shift key (either left or right Shift)
            shiftPressed = keyboardState[SDL_SCANCODE_LSHIFT] != 0 || keyboardState[SDL_SCANCODE_RSHIFT] != 0;
        }

        // Update editor camera (when camera control is active, even if mouse left scene view)
        // Camera movement and rotation only work when right mouse button is held
        if (m_cameraControlActive)
        {
            m_editorCamera->Update(deltaTime, m_rightMouseDown, m_mouseDeltaX, m_mouseDeltaY,
                                    wPressed, aPressed, sPressed, dPressed, qPressed, ePressed, shiftPressed);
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
        
        // Display current scene name at the top
        std::string sceneName = "...";
        if (!m_currentSceneFilePath.empty())
        {
            // All scenes are stored as "scenes/SceneName.scene", extract just the name
            std::filesystem::path scenePath(m_currentSceneFilePath);
            sceneName = scenePath.stem().string();  // stem() removes extension and directory
            if (sceneName.empty())
            {
                sceneName = "...";
            }
        }
        
        // Display scene name with styling
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 1.0f, 1.0f, 0.8f));
        ImGui::Text("Scene: %s", sceneName.c_str());
        ImGui::PopStyleColor();
        ImGui::Separator();
        ImGui::Spacing();
        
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
            ImGui::SetWindowSize(ImVec2(600, 200), ImGuiCond_FirstUseEver);
            
            // Scene selection dropdown
            auto& resourceManager = ResourceManager::GetInstance();
            auto scenePaths = resourceManager.GetAllScenePaths();
            
            static int selectedSceneIndex = -1;
            std::string currentSelection = selectedSceneIndex >= 0 && selectedSceneIndex < static_cast<int>(scenePaths.size()) 
                ? scenePaths[selectedSceneIndex] 
                : "";
            
            if (ImGui::BeginCombo("Select Scene", currentSelection.empty() ? "None" : currentSelection.c_str()))
            {
                for (int i = 0; i < static_cast<int>(scenePaths.size()); i++)
                {
                    bool isSelected = (selectedSceneIndex == i);
                    if (ImGui::Selectable(scenePaths[i].c_str(), isSelected))
                    {
                        selectedSceneIndex = i;
                        strncpy_s(m_fileDialogBuffer, scenePaths[i].c_str(), sizeof(m_fileDialogBuffer) - 1);
                        m_fileDialogBuffer[sizeof(m_fileDialogBuffer) - 1] = '\0';
                    }
                    if (isSelected)
                    {
                        ImGui::SetItemDefaultFocus();
                    }
                }
                ImGui::EndCombo();
            }
            
            ImGui::Spacing();
            
            if (ImGui::Button("Open", ImVec2(120, 0)))
            {
                auto core = m_core.lock();
                if (core)
                {
                    // Only allow opening if a scene is selected
                    if (selectedSceneIndex >= 0 && selectedSceneIndex < static_cast<int>(scenePaths.size()))
                    {
                        std::string filePath = scenePaths[selectedSceneIndex];
                        
                        auto scene = SceneSerializer::DeserializeScene(filePath, core->GetWeakCore());
                        if (scene)
                        {
                            core->SetActiveScene(scene);
                            m_currentSceneFilePath = filePath;
                            // Update EditorScene file path if it's an EditorScene
                            auto editorScene = std::dynamic_pointer_cast<EditorScene>(scene);
                            if (editorScene)
                            {
                                editorScene->SetSceneFilePath(filePath);
                            }
                            m_sceneIsDirty = false;
                            // Clear selections when loading new scene
                            m_selectedGameObject.reset();
                            m_selectedUIObject.reset();
                            selectedSceneIndex = -1;  // Reset selection
                            std::cout << "Scene opened: " << filePath << std::endl;
                            ImGui::CloseCurrentPopup();
                        }
                        else
                        {
                            m_errorMessage = "Failed to open scene: " + filePath;
                            m_showErrorDialog = true;
                            std::cerr << m_errorMessage << std::endl;
                        }
                    }
                    else
                    {
                        m_errorMessage = "Please select a scene to open";
                        m_showErrorDialog = true;
                    }
                }
            }
            ImGui::SameLine();
            if (ImGui::Button("Cancel", ImVec2(120, 0)))
            {
                selectedSceneIndex = -1;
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
            ImGui::SetWindowSize(ImVec2(600, 150), ImGuiCond_FirstUseEver);
            ImGui::InputText("Scene File Path", m_fileDialogBuffer, sizeof(m_fileDialogBuffer));
            if (ImGui::Button("Save", ImVec2(120, 0)))
            {
                auto core = m_core.lock();
                if (core)
                {
                    auto scene = core->GetActiveScene();
                    if (scene)
                    {
                        std::string filePath = m_fileDialogBuffer;
                        // Auto-append .scene extension if not present
                        if (filePath.find(".scene") == std::string::npos)
                        {
                            filePath += ".scene";
                        }
                        
                        if (SceneSerializer::SerializeScene(scene, filePath))
                        {
                            m_currentSceneFilePath = filePath;
                            // Update EditorScene file path if it's an EditorScene
                            auto editorScene = std::dynamic_pointer_cast<EditorScene>(scene);
                            if (editorScene)
                            {
                                editorScene->SetSceneFilePath(filePath);
                            }
                            m_sceneIsDirty = false;
                            // Check if we should run game after save
                            if (m_pendingRunGameAfterSave)
                            {
                                m_requestRunGame = true;
                                m_pendingRunGameAfterSave = false;
                            }
                            std::cout << "Scene saved: " << filePath << std::endl;
                            ImGui::CloseCurrentPopup();
                        }
                        else
                        {
                            m_errorMessage = "Failed to save scene: " + filePath;
                            m_showErrorDialog = true;
                            std::cerr << m_errorMessage << std::endl;
                        }
                    }
                }
            }
            ImGui::SameLine();
            if (ImGui::Button("Cancel", ImVec2(120, 0)))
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
            ImGui::SetWindowSize(ImVec2(600, 150), ImGuiCond_FirstUseEver);
            ImGui::InputText("Scene File Path", m_fileDialogBuffer, sizeof(m_fileDialogBuffer));
            if (ImGui::Button("Save", ImVec2(120, 0)))
            {
                auto core = m_core.lock();
                if (core)
                {
                    auto scene = core->GetActiveScene();
                    if (scene)
                    {
                        std::string filePath = m_fileDialogBuffer;
                        // Auto-append .scene extension if not present
                        if (filePath.find(".scene") == std::string::npos)
                        {
                            filePath += ".scene";
                        }
                        
                        if (SceneSerializer::SerializeScene(scene, filePath))
                        {
                            m_currentSceneFilePath = filePath;
                            // Update EditorScene file path if it's an EditorScene
                            auto editorScene = std::dynamic_pointer_cast<EditorScene>(scene);
                            if (editorScene)
                            {
                                editorScene->SetSceneFilePath(filePath);
                            }
                            m_sceneIsDirty = false;
                            
                            // Add the scene to ResourceManager's scene list if it's a new scene
                            auto& resourceManager = ResourceManager::GetInstance();
                            resourceManager.AddScenePath(filePath);
                            
                            // Perform pending action after save
                            if (m_pendingRunGameAfterSave)
                            {
                                m_requestRunGame = true;
                                m_pendingRunGameAfterSave = false;
                            }
                            else if (m_pendingNewScene)
                            {
                                // Create new scene after save
                                auto newScene = std::make_shared<EditorScene>(core->GetWeakCore(), "");
                                core->SetActiveScene(newScene);
                                newScene->Setup();
                                m_currentSceneFilePath = "";
                                m_sceneIsDirty = false;
                                m_selectedGameObject.reset();
                                m_selectedUIObject.reset();
                                m_pendingNewScene = false;
                                std::cout << "New Scene created after save" << std::endl;
                            }
                            else if (m_pendingOpenScene)
                            {
                                // Open scene dialog after save
                                m_showOpenSceneDialog = true;
                                if (!m_currentSceneFilePath.empty())
                                {
                                    strncpy_s(m_fileDialogBuffer, m_currentSceneFilePath.c_str(), sizeof(m_fileDialogBuffer) - 1);
                                    m_fileDialogBuffer[sizeof(m_fileDialogBuffer) - 1] = '\0';
                                }
                                else
                                {
                                    strncpy_s(m_fileDialogBuffer, "assets/scenes/", sizeof(m_fileDialogBuffer) - 1);
                                    m_fileDialogBuffer[sizeof(m_fileDialogBuffer) - 1] = '\0';
                                }
                                m_pendingOpenScene = false;
                            }
                            
                            std::cout << "Scene saved as: " << filePath << std::endl;
                            ImGui::CloseCurrentPopup();
                        }
                        else
                        {
                            m_errorMessage = "Failed to save scene: " + filePath;
                            m_showErrorDialog = true;
                            std::cerr << m_errorMessage << std::endl;
                        }
                    }
                }
            }
            ImGui::SameLine();
            if (ImGui::Button("Cancel", ImVec2(120, 0)))
            {
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }

        // Handle error dialog
        if (m_showErrorDialog)
        {
            ImGui::OpenPopup("Error");
            m_showErrorDialog = false;
        }
        if (ImGui::BeginPopupModal("Error", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
        {
            ImGui::Text("Error:");
            ImGui::TextWrapped("%s", m_errorMessage.c_str());
            ImGui::Separator();
            if (ImGui::Button("OK", ImVec2(120, 0)))
            {
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }

        // Handle unsaved changes dialog
        if (m_showUnsavedChangesDialog)
        {
            ImGui::OpenPopup("Unsaved Changes");
            m_showUnsavedChangesDialog = false;
        }
        if (ImGui::BeginPopupModal("Unsaved Changes", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
        {
            ImGui::Text("You have unsaved changes in the scene.");
            ImGui::Text("Do you want to save before continuing?");
            ImGui::Separator();

            if (ImGui::Button("Save", ImVec2(120, 0)))
            {
                auto core = m_core.lock();
                if (core)
                {
                    auto scene = core->GetActiveScene();
                    if (scene)
                    {
                        if (m_currentSceneFilePath.empty())
                        {
                            // Need to save as - pre-fill with assets/scenes/
                            m_showSaveSceneAsDialog = true;
                            strncpy_s(m_fileDialogBuffer, "assets/scenes/", sizeof(m_fileDialogBuffer) - 1);
                            m_fileDialogBuffer[sizeof(m_fileDialogBuffer) - 1] = '\0';
                        }
                        else
                        {
                            // Save to current file
                            if (SceneSerializer::SerializeScene(scene, m_currentSceneFilePath))
                            {
                                m_sceneIsDirty = false;
                                // Perform pending action after save
                                if (m_pendingRunGameAfterSave)
                                {
                                    m_requestRunGame = true;
                                    m_pendingRunGameAfterSave = false;
                                }
                                else if (m_pendingNewScene)
                                {
                                    // Create new scene after save
                                    auto newScene = std::make_shared<EditorScene>(core->GetWeakCore(), "");
                                    core->SetActiveScene(newScene);
                                    newScene->Setup();
                                    m_currentSceneFilePath = "";
                                    m_sceneIsDirty = false;
                                    m_selectedGameObject.reset();
                                    m_selectedUIObject.reset();
                                    m_pendingNewScene = false;
                                    std::cout << "New Scene created after save" << std::endl;
                                }
                                else if (m_pendingOpenScene)
                                {
                                    // Open scene dialog after save
                                    m_showOpenSceneDialog = true;
                                    if (!m_currentSceneFilePath.empty())
                                    {
                                        strncpy_s(m_fileDialogBuffer, m_currentSceneFilePath.c_str(), sizeof(m_fileDialogBuffer) - 1);
                                        m_fileDialogBuffer[sizeof(m_fileDialogBuffer) - 1] = '\0';
                                    }
                                    else
                                    {
                                        strncpy_s(m_fileDialogBuffer, "assets/scenes/", sizeof(m_fileDialogBuffer) - 1);
                                        m_fileDialogBuffer[sizeof(m_fileDialogBuffer) - 1] = '\0';
                                    }
                                    m_pendingOpenScene = false;
                                }
                            }
                        }
                    }
                }
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            if (ImGui::Button("Don't Save", ImVec2(120, 0)))
            {
                m_sceneIsDirty = false;
                // Perform pending action without saving
                if (m_pendingRunGameAfterSave)
                {
                    m_requestRunGame = true;
                    m_pendingRunGameAfterSave = false;
                }
                else if (m_pendingNewScene)
                {
                    auto core = m_core.lock();
                    if (core)
                    {
                        auto newScene = std::make_shared<EditorScene>(core->GetWeakCore(), "");
                        core->SetActiveScene(newScene);
                        newScene->Setup();
                        m_currentSceneFilePath = "";
                        m_sceneIsDirty = false;
                        m_selectedGameObject.reset();
                        m_selectedUIObject.reset();
                        std::cout << "New Scene created (unsaved changes discarded)" << std::endl;
                    }
                    m_pendingNewScene = false;
                }
                else if (m_pendingOpenScene)
                {
                    m_showOpenSceneDialog = true;
                    if (!m_currentSceneFilePath.empty())
                    {
                        strncpy_s(m_fileDialogBuffer, m_currentSceneFilePath.c_str(), sizeof(m_fileDialogBuffer) - 1);
                        m_fileDialogBuffer[sizeof(m_fileDialogBuffer) - 1] = '\0';
                    }
                    else
                    {
                        strncpy_s(m_fileDialogBuffer, "assets/scenes/", sizeof(m_fileDialogBuffer) - 1);
                        m_fileDialogBuffer[sizeof(m_fileDialogBuffer) - 1] = '\0';
                    }
                    m_pendingOpenScene = false;
                }
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            if (ImGui::Button("Cancel", ImVec2(120, 0)))
            {
                m_pendingRunGameAfterSave = false;
                m_pendingNewScene = false;
                m_pendingOpenScene = false;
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
            // Engine menu
            if (ImGui::BeginMenu("Engine"))
            {
                if (ImGui::MenuItem("Exit"))
                {
                    auto core = m_core.lock();
                    if (core)
                    {
                        // Request exit instead of calling Stop() immediately
                        // This allows the current ImGui frame to complete before shutdown,
                        // preventing access violations when ImGui tries to clean up menus
                        core->RequestExit();
                    }
                }
                ImGui::EndMenu();
            }

            // Scene menu
            if (ImGui::BeginMenu("Scene"))
            {
                if (ImGui::MenuItem("New Scene"))
                {
                    // Check for unsaved changes
                    if (m_sceneIsDirty)
                    {
                        m_showUnsavedChangesDialog = true;
                        m_pendingNewScene = true;
                        m_pendingOpenScene = false;
                    }
                    else
                    {
                        auto core = m_core.lock();
                        if (core)
                        {
                            // Create empty EditorScene
                            auto newScene = std::make_shared<EditorScene>(core->GetWeakCore(), "");
                            core->SetActiveScene(newScene);
                            newScene->Setup();  // Setup will be empty for new scene
                            m_currentSceneFilePath = "";
                            m_sceneIsDirty = false;
                            // Clear selections when creating new scene
                            m_selectedGameObject.reset();
                            m_selectedUIObject.reset();
                            std::cout << "New Scene created" << std::endl;
                        }
                    }
                }
                if (ImGui::MenuItem("Open Scene"))
                {
                    // Check for unsaved changes
                    if (m_sceneIsDirty)
                    {
                        m_showUnsavedChangesDialog = true;
                        m_pendingOpenScene = true;
                        m_pendingNewScene = false;
                    }
                    else
                    {
                        m_showOpenSceneDialog = true;
                        // Pre-fill with current scene path if available
                        if (!m_currentSceneFilePath.empty())
                        {
                            strncpy_s(m_fileDialogBuffer, m_currentSceneFilePath.c_str(), sizeof(m_fileDialogBuffer) - 1);
                            m_fileDialogBuffer[sizeof(m_fileDialogBuffer) - 1] = '\0';
                        }
                        else
                        {
                            strncpy_s(m_fileDialogBuffer, "assets/scenes/", sizeof(m_fileDialogBuffer) - 1);
                            m_fileDialogBuffer[sizeof(m_fileDialogBuffer) - 1] = '\0';
                        }
                    }
                }
                if (ImGui::MenuItem("Save Scene"))
                {
                    auto core = m_core.lock();
                    if (core)
                    {
                        auto scene = core->GetActiveScene();
                        if (scene)
                        {
                            // Try to get file path from EditorScene if current path is empty
                            if (m_currentSceneFilePath.empty())
                            {
                                auto editorScene = std::dynamic_pointer_cast<EditorScene>(scene);
                                if (editorScene && !editorScene->GetSceneFilePath().empty())
                                {
                                    m_currentSceneFilePath = editorScene->GetSceneFilePath();
                                }
                            }
                            
                            if (m_currentSceneFilePath.empty())
                            {
                                // Still empty, show Save As dialog
                                m_showSaveSceneAsDialog = true;
                                strncpy_s(m_fileDialogBuffer, "assets/scenes/", sizeof(m_fileDialogBuffer) - 1);
                                m_fileDialogBuffer[sizeof(m_fileDialogBuffer) - 1] = '\0';
                            }
                            else
                            {
                                // Save to current filepath
                                if (SceneSerializer::SerializeScene(scene, m_currentSceneFilePath))
                                {
                                    m_sceneIsDirty = false;
                                    // Ensure scene is in ResourceManager's list
                                    auto& resourceManager = ResourceManager::GetInstance();
                                    resourceManager.AddScenePath(m_currentSceneFilePath);
                                    std::cout << "Scene saved: " << m_currentSceneFilePath << std::endl;
                                }
                            }
                        }
                    }
                }
                if (ImGui::MenuItem("Save Scene As"))
                {
                    m_showSaveSceneAsDialog = true;
                    // Pre-fill with current scene path if available, otherwise use default
                    if (!m_currentSceneFilePath.empty())
                    {
                        strncpy_s(m_fileDialogBuffer, m_currentSceneFilePath.c_str(), sizeof(m_fileDialogBuffer) - 1);
                        m_fileDialogBuffer[sizeof(m_fileDialogBuffer) - 1] = '\0';
                    }
                    else
                    {
                        // Try to get from EditorScene
                        auto core = m_core.lock();
                        if (core)
                        {
                            auto scene = core->GetActiveScene();
                            if (scene)
                            {
                                auto editorScene = std::dynamic_pointer_cast<EditorScene>(scene);
                                if (editorScene && !editorScene->GetSceneFilePath().empty())
                                {
                                    strncpy_s(m_fileDialogBuffer, editorScene->GetSceneFilePath().c_str(), sizeof(m_fileDialogBuffer) - 1);
                                    m_fileDialogBuffer[sizeof(m_fileDialogBuffer) - 1] = '\0';
                                }
                                else
                                {
                                    strncpy_s(m_fileDialogBuffer, "assets/scenes/", sizeof(m_fileDialogBuffer) - 1);
                                    m_fileDialogBuffer[sizeof(m_fileDialogBuffer) - 1] = '\0';
                                }
                            }
                            else
                            {
                                strncpy_s(m_fileDialogBuffer, "assets/scenes/", sizeof(m_fileDialogBuffer) - 1);
                                m_fileDialogBuffer[sizeof(m_fileDialogBuffer) - 1] = '\0';
                            }
                        }
                        else
                        {
                            strncpy_s(m_fileDialogBuffer, "assets/scenes/", sizeof(m_fileDialogBuffer) - 1);
                            m_fileDialogBuffer[sizeof(m_fileDialogBuffer) - 1] = '\0';
                        }
                    }
                }
                ImGui::EndMenu();
            }

            // Rendering menu (formerly Settings)
            if (ImGui::BeginMenu("Rendering"))
            {
                if (ImGui::MenuItem("Edit Background"))
                {
                    m_showBackgroundColorEditor = true;
                }
                if (ImGui::MenuItem("Shadow Settings"))
                {
                    m_showShadowSettings = true;
                }
                ImGui::EndMenu();
            }

            // Post Processing menu
            RenderPostProcessingMenu();

            // Direct button in menu bar (right-aligned)
            ImGui::SameLine(ImGui::GetWindowWidth() - 100);  // Position near right edge
            if (ImGui::Button("Run Game"))
            {
                // Check if scene is dirty before running
                if (m_sceneIsDirty)
                {
                    m_showUnsavedChangesDialog = true;
                    m_pendingRunGameAfterSave = true;  // Set to true so game runs after save/don't save
                }
                else
                {
                    m_requestRunGame = true;
                }
                std::cout << "Run Game button clicked - requesting game mode switch..." << std::endl;
            }

            ImGui::EndMenuBar();
        }
        
        // Render post-processing parameters window if open
        if (m_showPostProcessingParameters)
        {
            RenderPostProcessingParametersWindow();
        }
        
        // Render background color editor window if open
        if (m_showBackgroundColorEditor)
        {
            RenderBackgroundColorEditor();
        }
        
        // Render shadow settings window if open
        if (m_showShadowSettings)
        {
            RenderShadowSettingsWindow();
        }
    }

    void EditorSystem::RenderPostProcessingMenu()
    {
        auto core = m_core.lock();
        if (!core)
        {
            return;
        }

        auto postProcessingSystem = core->GetPostProcessingSystem();
        if (!postProcessingSystem)
        {
            return;
        }

        if (ImGui::BeginMenu("Post Processing"))
        {
            // Get current state
            bool enabled = postProcessingSystem->IsEnabled();
            std::string selectedShader = postProcessingSystem->GetPostProcessingShaderName();
            bool hasShader = !selectedShader.empty();

            // Enable Postprocessing toggle
            bool enableButtonDisabled = !hasShader;
            if (enableButtonDisabled)
            {
                ImGui::BeginDisabled();
            }
            if (ImGui::MenuItem("Enable Postprocessing", nullptr, &enabled))
            {
                postProcessingSystem->SetEnabled(enabled);
                MarkSceneDirty();
            }
            if (enableButtonDisabled)
            {
                ImGui::EndDisabled();
            }

            ImGui::Separator();

            // Select postprocessing shader dropdown
            if (ImGui::BeginMenu("Select postprocessing shader"))
            {
                auto& resourceManager = ResourceManager::GetInstance();
                auto postProcessingShaders = resourceManager.GetPostProcessingShaderNames();

                if (ImGui::Selectable("None", selectedShader.empty()))
                {
                    postProcessingSystem->SetPostProcessingShader("");
                    MarkSceneDirty();
                }

                for (const auto& shaderName : postProcessingShaders)
                {
                    bool isSelected = (shaderName == selectedShader);
                    if (ImGui::Selectable(shaderName.c_str(), isSelected))
                    {
                        postProcessingSystem->SetPostProcessingShader(shaderName);
                        MarkSceneDirty();
                    }
                    if (isSelected)
                    {
                        ImGui::SetItemDefaultFocus();
                    }
                }
                ImGui::EndMenu();
            }

            ImGui::Separator();

            // Edit Parameters
            if (ImGui::MenuItem("Edit Parameters"))
            {
                m_showPostProcessingParameters = true;
            }

            ImGui::Separator();

            // View postprocessing
            if (ImGui::MenuItem("View postprocessing", nullptr, &m_viewPostProcessing))
            {
                // Toggle handled by ImGui::MenuItem with bool pointer
            }

            ImGui::EndMenu();
        }
    }

    void EditorSystem::RenderPostProcessingParametersWindow()
    {
        auto core = m_core.lock();
        if (!core)
        {
            return;
        }

        auto postProcessingSystem = core->GetPostProcessingSystem();
        if (!postProcessingSystem)
        {
            return;
        }

        std::string selectedShader = postProcessingSystem->GetPostProcessingShaderName();
        if (selectedShader.empty())
        {
            m_showPostProcessingParameters = false;
            return;
        }

        ImGui::Begin("Post Processing Parameters", &m_showPostProcessingParameters);

        ImGui::Text("Shader: %s", selectedShader.c_str());
        ImGui::Separator();

        // Get all parameters
        const auto& parameters = postProcessingSystem->GetAllParameters();

        // For Bloom shader, show specific parameters
        if (selectedShader == "Bloom")
        {
            float blurPasses = postProcessingSystem->GetParameter("blurPasses");
            float blurDistance = postProcessingSystem->GetParameter("blurDistance");
            float gamma = postProcessingSystem->GetParameter("gamma");

            int blurPassesInt = static_cast<int>(blurPasses);
            if (ImGui::SliderInt("Blur Passes", &blurPassesInt, 1, 50))
            {
                postProcessingSystem->SetParameter("blurPasses", static_cast<float>(blurPassesInt));
                MarkSceneDirty();
            }
            ImGui::TextDisabled("Number of blur iterations (more passes = smoother blur)");

            ImGui::Spacing();

            if (ImGui::SliderFloat("Blur Distance", &blurDistance, 0.1f, 10.0f))
            {
                postProcessingSystem->SetParameter("blurDistance", blurDistance);
                MarkSceneDirty();
            }
            ImGui::TextDisabled("Controls the blur spread distance (higher = more blur)");

            ImGui::Spacing();

            if (ImGui::SliderFloat("Gamma", &gamma, 0.1f, 3.0f))
            {
                postProcessingSystem->SetParameter("gamma", gamma);
                MarkSceneDirty();
            }
            ImGui::TextDisabled("Gamma correction for tone mapping");
        }
        // For Blur shader, show blur-specific parameters
        else if (selectedShader == "Blur")
        {
            float blurPasses = postProcessingSystem->GetParameter("blurPasses");
            float blurDistance = postProcessingSystem->GetParameter("blurDistance");

            int blurPassesInt = static_cast<int>(blurPasses);
            if (ImGui::SliderInt("Blur Passes", &blurPassesInt, 1, 50))
            {
                postProcessingSystem->SetParameter("blurPasses", static_cast<float>(blurPassesInt));
                MarkSceneDirty();
            }
            ImGui::TextDisabled("Number of blur iterations (more passes = smoother blur)");

            ImGui::Spacing();

            if (ImGui::SliderFloat("Blur Distance", &blurDistance, 0.1f, 10.0f))
            {
                postProcessingSystem->SetParameter("blurDistance", blurDistance);
                MarkSceneDirty();
            }
            ImGui::TextDisabled("Controls the blur spread distance (higher = more blur)");
        }
        // For base PostProcessing shader, show no parameters (it's a simple passthrough)
        else if (selectedShader == "PostProcessing")
        {
            ImGui::TextDisabled("This shader has no parameters.");
        }
        else
        {
            // TODO : Other shaders parameter support
            std::cerr << "EditorSystem: Addtional shader parameter support not implemented: " << selectedShader << std::endl;
        }

        ImGui::End();
    }

    void EditorSystem::RenderBackgroundColorEditor()
    {
        auto core = m_core.lock();
        if (!core)
        {
            return;
        }

        auto scene = core->GetActiveScene();
        if (!scene)
        {
            m_showBackgroundColorEditor = false;
            return;
        }

        ImGui::Begin("Edit Background", &m_showBackgroundColorEditor);

        glm::vec4 backgroundColor = scene->GetBackgroundColor();
        float colorArray[4] = { backgroundColor.r, backgroundColor.g, backgroundColor.b, backgroundColor.a };

        if (ImGui::ColorEdit4("Background Color", colorArray))
        {
            backgroundColor = glm::vec4(colorArray[0], colorArray[1], colorArray[2], colorArray[3]);
            scene->SetBackgroundColor(backgroundColor);
            MarkSceneDirty();
        }

        ImGui::Spacing();
        ImGui::TextDisabled("This color will be used to clear the scene background.");

        ImGui::End();
    }

    void EditorSystem::RenderShadowSettingsWindow()
    {
        auto core = m_core.lock();
        if (!core)
        {
            return;
        }

        auto renderSystem = core->GetRenderSystem();
        if (!renderSystem)
        {
            m_showShadowSettings = false;
            return;
        }

        ImGui::Begin("Shadow Settings", &m_showShadowSettings);

        // Enable/Disable shadow mapping
        bool shadowEnabled = renderSystem->IsShadowEnabled();
        if (ImGui::Checkbox("Enable Shadow Mapping", &shadowEnabled))
        {
            renderSystem->SetShadowEnabled(shadowEnabled);
            MarkSceneDirty();
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        // Shadow map resolution
        int shadowResolution = renderSystem->GetShadowResolution();
        if (shadowResolution == 0)
        {
            shadowResolution = 2048;  // Default value
        }

        if (ImGui::InputInt("Shadow Map Resolution", &shadowResolution, 256, 512))
        {
            // Clamp resolution to reasonable values
            if (shadowResolution < 256)
            {
                shadowResolution = 256;
            }
            else if (shadowResolution > 8192)
            {
                shadowResolution = 8192;
            }

            renderSystem->SetShadowResolution(shadowResolution);
            MarkSceneDirty();
        }

        ImGui::Spacing();
        ImGui::TextDisabled("Shadow map will be %dx%d (1:1 aspect ratio)", shadowResolution, shadowResolution);
        ImGui::Spacing();
        ImGui::TextDisabled("Higher resolution = better shadow quality but more GPU memory.");

        ImGui::End();
    }

    void EditorSystem::RenderHierarchy()
    {
        // Title
        ImGui::Text("Hierarchy");
        
        // Mode switching buttons
        if (ImGui::Button("GameObjects", ImVec2(95.0f, 0.0f)))
        {
            m_hierarchyMode = HierarchyMode::GameObjects;
            m_selectedUIObject.reset();
        }
        ImGui::SameLine(ImGui::GetContentRegionAvail().x - 95.0f);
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
                    
                    // Find root GameObjects (those without parents)
                    std::vector<GameObjectPtr> rootGameObjects;
                    for (const auto& gameObject : gameObjects)
                    {
                        if (!gameObject->IsAlive())
                        {
                            continue;
                        }
                        
                        // Only add if it has no parent
                        if (!gameObject->GetParent())
                        {
                            rootGameObjects.push_back(gameObject);
                        }
                    }
                    
                    // Render root GameObjects and their children recursively
                    for (const auto& gameObject : rootGameObjects)
                    {
                        RenderGameObjectHierarchy(gameObject, 0);
                    }

                    // Add buttons at bottom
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
                                MarkSceneDirty();
                            }
                        }
                    }
                    
                    // Duplicate GameObject button
                    bool canDuplicate = m_selectedGameObject != nullptr;
                    if (!canDuplicate) ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * 0.5f);
                    
                    if (ImGui::Button("Duplicate GameObject", ImVec2(-1, 0)) && canDuplicate)
                    {
                        if (auto duplicated = DuplicateGameObject(m_selectedGameObject))
                        {
                            m_selectedGameObject = duplicated;
                            m_selectedUIObject.reset();
                            MarkSceneDirty();
                        }
                    }
                    
                    if (!canDuplicate) ImGui::PopStyleVar();
                    
                    // Parent Object button
                    if (m_waitingForChildSelection || m_waitingForParentSelection)
                    {
                        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(1.0f, 1.0f, 0.0f, 0.5f));
                        if (ImGui::Button(m_waitingForChildSelection ? "Select Child Object..." : "Select Parent Object...", ImVec2(-1, 0)))
                        {
                            // Cancel parenting mode
                            m_waitingForChildSelection = false;
                            m_waitingForParentSelection = false;
                            m_pendingChildObject.reset();
                        }
                        ImGui::PopStyleColor();
                    }
                    else
                    {
                        if (ImGui::Button("Parent Object", ImVec2(-1, 0)))
                        {
                            // Start parenting mode - wait for child selection
                            m_waitingForChildSelection = true;
                            m_pendingChildObject.reset();
                        }
                    }
                    
                    // Unparent button
                    bool canUnparent = m_selectedGameObject && m_selectedGameObject->GetParent();
                    if (!canUnparent) ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * 0.5f);
                    
                    if (ImGui::Button("Unparent", ImVec2(-1, 0)) && canUnparent)
                    {
                        m_selectedGameObject->SetParent(nullptr);
                        MarkSceneDirty();
                    }
                    
                    if (!canUnparent) ImGui::PopStyleVar();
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

                        // Use unique ID for selection (use object pointer to ensure uniqueness)
                        ImGui::PushID(static_cast<void*>(uiObject.get()));
                        
                        // Use UIObject name (ensure it's never empty for ImGui)
                        std::string label = uiObject->GetName();
                        if (label.empty())
                        {
                            label = "UIObject";
                        }

                        // Check if this UIObject is selected
                        bool isSelected = (m_selectedUIObject.get() == uiObject.get());
                        
                        if (ImGui::Selectable(label.c_str(), isSelected))
                        {
                            // If clicking the already selected UIObject, deselect it
                            if (isSelected)
                            {
                                m_selectedUIObject.reset();
                            }
                            else
                            {
                                m_selectedUIObject = uiObject;
                                m_selectedGameObject.reset();
                            }
                        }
                        
                        ImGui::PopID();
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
                                
                                // Ensure UIObject is added to UISystem immediately so it appears in editor view
                                auto uiSystem = core->GetUISystem();
                                if (uiSystem && uiSystem->IsInitialized())
                                {
                                    uiSystem->AddUIObject(newUIObject);
                                    // Ensure UIObject is started so components are initialized
                                    newUIObject->Start();
                                }
                                
                                m_selectedUIObject = newUIObject;
                                m_selectedGameObject.reset();
                                MarkSceneDirty();
                            }
                        }
                    }
                }
            }
        }
    }

    void EditorSystem::RenderGameObjectHierarchy(GameObjectPtr gameObject, int depth)
    {
        if (!gameObject || !gameObject->IsAlive())
        {
            return;
        }

        ImGui::PushID(static_cast<void*>(gameObject.get()));
        
        std::string label = gameObject->GetName().empty() ? "GameObject" : gameObject->GetName();
        bool isSelected = (m_selectedGameObject.get() == gameObject.get());
        bool shouldHighlight = (m_waitingForChildSelection || m_waitingForParentSelection);
        
        if (shouldHighlight)
        {
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 1.0f, 0.0f, 1.0f));
        }
        
        // Get alive children
        const auto& children = gameObject->GetChildren();
        std::vector<GameObjectPtr> aliveChildren;
        for (const auto& child : children)
        {
            if (child && child->IsAlive())
            {
                aliveChildren.push_back(child);
            }
        }
        bool hasChildren = !aliveChildren.empty();
        
        // Setup tree node flags
        ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanAvailWidth;
        if (isSelected) flags |= ImGuiTreeNodeFlags_Selected;
        if (!hasChildren) flags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;
        
        bool nodeOpen = ImGui::TreeNodeEx(label.c_str(), flags);
        
        // Handle selection
        if (ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen())
        {
            HandleGameObjectSelection(gameObject);
        }
        
        if (shouldHighlight)
        {
            ImGui::PopStyleColor();
        }
        
        if (hasChildren && nodeOpen)
        {
            for (const auto& child : aliveChildren)
            {
                RenderGameObjectHierarchy(child, depth + 1);
            }
            ImGui::TreePop();
        }
        
        ImGui::PopID();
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
            
            // Update UI anchors when viewport size changes (UI is rendered in viewport)
            auto activeScene = core->GetActiveScene();
            if (activeScene)
            {
                activeScene->UpdateUIAnchors(viewportWidth, viewportHeight);
            }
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
                
                // UI anchor system handles positioning automatically
                // No need to manually adjust positions here
                
                // Set up rendering state for UI
                uiSystem->BeginRender();
                
                // Render UIObjects - anchor system handles positioning
                uiSystem->Render(viewportWidth, viewportHeight);
                
                // End rendering state
                uiSystem->EndRender();
                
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
            MarkSceneDirty();
        }

        // Rotation
        glm::vec3 rotation = transform->GetRotation();
        float rot[3] = { rotation.x, rotation.y, rotation.z };
        if (ImGui::DragFloat3("Rotation", rot, 1.0f))
        {
            transform->SetRotation(glm::vec3(rot[0], rot[1], rot[2]));
            MarkSceneDirty();
        }

        // Scale - editable with validation
        glm::vec3 scale = transform->GetScale();
        float scaleArr[3] = { scale.x, scale.y, scale.z };
        
        // Clamp scale values to prevent zero or negative values
        const float minScale = 0.001f;  // Minimum scale to prevent rendering issues
        const float maxScale = 1000.0f; // Maximum scale to prevent extreme values
        
        // Use DragFloat3 with min/max constraints
        if (ImGui::DragFloat3("Scale", scaleArr, 0.01f, minScale, maxScale, "%.3f"))
        {
            // Validate and clamp each component
            glm::vec3 newScale;
            newScale.x = glm::clamp(scaleArr[0], minScale, maxScale);
            newScale.y = glm::clamp(scaleArr[1], minScale, maxScale);
            newScale.z = glm::clamp(scaleArr[2], minScale, maxScale);
            
            transform->SetScale(newScale);
            MarkSceneDirty();
        }
    }

    void EditorSystem::RenderCameraInspector(std::shared_ptr<CameraComponent> camera)
    {
        if (!camera)
        {
            return;
        }

        // Control Mode
        int controlMode = static_cast<int>(camera->GetControlMode());
        const char* modeNames[] = { "Rotation", "Look At" };
        if (ImGui::Combo("Control Mode", &controlMode, modeNames, 2))
        {
            camera->SetControlMode(static_cast<CameraComponent::ControlMode>(controlMode));
            MarkSceneDirty();
        }

        // Look At Position (only visible in LOOK_AT mode)
        if (camera->GetControlMode() == CameraComponent::LOOK_AT)
        {
            glm::vec3 lookAt = camera->GetLookAt();
            float lookAtPos[3] = { lookAt.x, lookAt.y, lookAt.z };
            if (ImGui::DragFloat3("Look At Position", lookAtPos, 0.1f))
            {
                camera->SetLookAt(glm::vec3(lookAtPos[0], lookAtPos[1], lookAtPos[2]));
                MarkSceneDirty();
            }
        }

        // FOV
        float fov = camera->GetFOV();
        if (ImGui::DragFloat("FOV", &fov, 1.0f, 30.0f, 120.0f))
        {
            camera->SetFOV(fov);
            MarkSceneDirty();
        }

        // Near Plane
        float nearPlane = camera->GetNearPlane();
        if (ImGui::DragFloat("Near Plane", &nearPlane, 0.01f, 0.01f, 10.0f))
        {
            camera->SetNearFar(nearPlane, camera->GetFarPlane());
            MarkSceneDirty();
        }

        // Far Plane
        float farPlane = camera->GetFarPlane();
        if (ImGui::DragFloat("Far Plane", &farPlane, 1.0f, 10.0f, 1000.0f))
        {
            camera->SetNearFar(camera->GetNearPlane(), farPlane);
            MarkSceneDirty();
        }
    }

    void EditorSystem::RenderRenderInspector(std::shared_ptr<RenderComponent> render)
    {
        if (!render)
        {
            return;
        }

        auto& resourceManager = ResourceManager::GetInstance();

        // Model dropdown
        std::string currentModel = render->GetModelPath();
        if (ImGui::BeginCombo("Model", currentModel.empty() ? "None" : currentModel.c_str()))
        {
            if (ImGui::Selectable("None", currentModel.empty()))
            {
                render->SetModel("");
                MarkSceneDirty();
            }
            auto modelPaths = resourceManager.GetAllModelPaths();
            for (const auto& path : modelPaths)
            {
                bool isSelected = (path == currentModel);
                if (ImGui::Selectable(path.c_str(), isSelected))
                {
                    render->SetModel(path);
                    MarkSceneDirty();
                }
                if (isSelected)
                {
                    ImGui::SetItemDefaultFocus();
                }
            }
            ImGui::EndCombo();
        }

        // Texture dropdown
        std::string currentTexture = render->GetTexturePath();
        if (ImGui::BeginCombo("Texture", currentTexture.empty() ? "None" : currentTexture.c_str()))
        {
            if (ImGui::Selectable("None", currentTexture.empty()))
            {
                render->SetTexture("");
                MarkSceneDirty();
            }
            auto texturePaths = resourceManager.GetAllTexturePaths();
            for (const auto& path : texturePaths)
            {
                bool isSelected = (path == currentTexture);
                if (ImGui::Selectable(path.c_str(), isSelected))
                {
                    render->SetTexture(path);
                    MarkSceneDirty();
                }
                if (isSelected)
                {
                    ImGui::SetItemDefaultFocus();
                }
            }
            ImGui::EndCombo();
        }

        // Texture Filter dropdown (Linear = default, mipmaps; Nearest = pixelated)
        const char* filterLabels[] = { "Linear", "Nearest" };
        TextureFilter currentFilter = render->GetTextureFilter();
        int filterIndex = (currentFilter == TextureFilter::Linear) ? 0 : 1;
        if (ImGui::BeginCombo("Texture Filter", filterLabels[filterIndex]))
        {
            for (int i = 0; i < 2; ++i)
            {
                bool isSelected = (filterIndex == i);
                if (ImGui::Selectable(filterLabels[i], isSelected))
                {
                    render->SetTextureFilter(i == 0 ? TextureFilter::Linear : TextureFilter::Nearest);
                    MarkSceneDirty();
                }
                if (isSelected)
                {
                    ImGui::SetItemDefaultFocus();
                }
            }
            ImGui::EndCombo();
        }

        // Shader dropdown
        std::string currentShader = render->GetShaderName();
        if (ImGui::BeginCombo("Shader", currentShader.empty() ? "None" : currentShader.c_str()))
        {
            if (ImGui::Selectable("None", currentShader.empty()))
            {
                // Set to "default" shader when "None" is selected
                render->SetShaderName("Default");
                auto shader = resourceManager.GetShader("Default");
                if (shader)
                {
                    render->SetShader(shader);
                }
                MarkSceneDirty();
            }
            auto shaderNames = resourceManager.GetAllShaderNames();
            for (const auto& name : shaderNames)
            {
                bool isSelected = (name == currentShader);
                if (ImGui::Selectable(name.c_str(), isSelected))
                {
                    render->SetShaderName(name);
                    auto shader = resourceManager.GetShader(name);
                    if (shader)
                    {
                        render->SetShader(shader);
                    }
                    MarkSceneDirty();
                }
                if (isSelected)
                {
                    ImGui::SetItemDefaultFocus();
                }
            }
            ImGui::EndCombo();
        }

        // Texture Tiling controls
        ImGui::Separator();
        ImGui::Spacing();
        bool tilingEnabled = render->IsTextureTilingEnabled();
        if (ImGui::Checkbox("Enable Texture Tiling", &tilingEnabled))
        {
            render->SetTextureTilingEnabled(tilingEnabled);
            MarkSceneDirty();
        }

        if (tilingEnabled)
        {
            glm::vec2 tilingScale = render->GetTextureTilingScale();
            if (ImGui::DragFloat2("Tiling Scale", &tilingScale.x, 0.1f, 0.1f, 100.0f, "%.2f"))
            {
                render->SetTextureTilingScale(tilingScale);
                MarkSceneDirty();
            }
        }

        // Backface Culling control
        ImGui::Separator();
        ImGui::Spacing();
        bool disableBackfaceCulling = render->IsBackfaceCullingDisabled();
        if (ImGui::Checkbox("Disable Backface Culling", &disableBackfaceCulling))
        {
            render->SetDisableBackfaceCulling(disableBackfaceCulling);
            MarkSceneDirty();
        }
    }

    void EditorSystem::RenderBoxColliderInspector(std::shared_ptr<BoxColliderComponent> boxCollider)
    {
        if (!boxCollider)
        {
            return;
        }

        ImGui::Text("BoxCollider");

        // Center Offset
        glm::vec3 centerOffset = boxCollider->GetCenterOffset();
        float center[3] = { centerOffset.x, centerOffset.y, centerOffset.z };
        if (ImGui::DragFloat3("Center Offset", center, 0.1f))
        {
            boxCollider->SetCenterOffset(glm::vec3(center[0], center[1], center[2]));
            MarkSceneDirty();
        }

        // Half Extents
        glm::vec3 halfExtents = boxCollider->GetHalfExtents();
        float extents[3] = { halfExtents.x, halfExtents.y, halfExtents.z };
        if (ImGui::DragFloat3("Half Extents", extents, 0.1f, 0.001f, 1000.0f))
        {
            boxCollider->SetHalfExtents(glm::vec3(extents[0], extents[1], extents[2]));
            MarkSceneDirty();
        }

        // Is Trigger
        bool isTrigger = boxCollider->IsTrigger();
        if (ImGui::Checkbox("Is Trigger", &isTrigger))
        {
            boxCollider->SetIsTrigger(isTrigger);
            MarkSceneDirty();
        }
    }

    void EditorSystem::RenderRigidbodyInspector(std::shared_ptr<RigidbodyComponent> rigidbody)
    {
        if (!rigidbody)
        {
            return;
        }

        ImGui::Text("Rigidbody");

        // Mass
        float mass = rigidbody->GetMass();
        if (ImGui::DragFloat("Mass", &mass, 0.1f, 0.001f, 1000.0f))
        {
            rigidbody->SetMass(mass);
            MarkSceneDirty();
        }

        // Use Gravity
        bool useGravity = rigidbody->GetUseGravity();
        if (ImGui::Checkbox("Use Gravity", &useGravity))
        {
            rigidbody->SetUseGravity(useGravity);
            MarkSceneDirty();
        }

        // Initial Velocity (editable)
        glm::vec3 initialVelocity = rigidbody->GetInitialVelocity();
        float initialVel[3] = { initialVelocity.x, initialVelocity.y, initialVelocity.z };
        if (ImGui::DragFloat3("Initial Velocity", initialVel, 0.1f))
        {
            rigidbody->SetInitialVelocity(glm::vec3(initialVel[0], initialVel[1], initialVel[2]));
            MarkSceneDirty();
        }

        // Velocity (read-only display - current runtime velocity)
        glm::vec3 velocity = rigidbody->GetVelocity();
        ImGui::Text("Velocity: (%.2f, %.2f, %.2f)", velocity.x, velocity.y, velocity.z);

        // Restitution
        float restitution = rigidbody->GetRestitution();
        if (ImGui::DragFloat("Restitution", &restitution, 0.01f, 0.0f, 1.0f))
        {
            rigidbody->SetRestitution(restitution);
            MarkSceneDirty();
        }

        // Friction
        float friction = rigidbody->GetFriction();
        if (ImGui::DragFloat("Friction", &friction, 0.01f, 0.0f, 1.0f))
        {
            rigidbody->SetFriction(friction);
            MarkSceneDirty();
        }
    }

    void EditorSystem::RenderScriptInspector(std::shared_ptr<ScriptComponent> script)
    {
        if (!script)
        {
            return;
        }

        // Use ScriptRegistry directly as it's the source of truth for available scripts
        auto& scriptRegistry = ScriptRegistry::GetInstance();

        // Script dropdown with search/filter capability
        std::string currentScript = script->GetScriptTypeName();
        std::string previewText = currentScript.empty() ? "None" : currentScript;
        
        if (ImGui::BeginCombo("Script", previewText.c_str()))
        {
            // Always show "None" option to clear the script
            if (ImGui::Selectable("None", currentScript.empty()))
            {
                script->SetScriptTypeName("");
                MarkSceneDirty();
            }
            
            // Get all available scripts from ScriptRegistry
            auto scriptNames = scriptRegistry.GetAllScriptNames();
            
            // Show all available scripts
            for (const auto& name : scriptNames)
            {
                bool isSelected = (name == currentScript);
                if (ImGui::Selectable(name.c_str(), isSelected))
                {
                    script->SetScriptTypeName(name);
                    MarkSceneDirty();
                }
                if (isSelected)
                {
                    ImGui::SetItemDefaultFocus();
                }
            }
            
            // Show message if no scripts are available
            if (scriptNames.empty())
            {
                ImGui::TextDisabled("No scripts available");
            }
            
            ImGui::EndCombo();
        }
        
        // Show current script status
        if (!currentScript.empty())
        {
            bool hasScript = scriptRegistry.HasScript(currentScript);
            if (!hasScript)
            {
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.0f, 0.0f, 1.0f));
                ImGui::TextWrapped("Warning: Script '%s' not found in registry!", currentScript.c_str());
                ImGui::PopStyleColor();
            }
            else
            {
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.0f, 1.0f, 0.0f, 1.0f));
                ImGui::Text("Script is registered and ready");
                ImGui::PopStyleColor();
            }
        }
    }

    void EditorSystem::RenderPointLightInspector(std::shared_ptr<PointLightComponent> pointLight)
    {
        if (!pointLight)
        {
            return;
        }

        // Color
        glm::vec3 color = pointLight->GetColor();
        float colorArray[3] = { color.x, color.y, color.z };
        if (ImGui::ColorEdit3("Color", colorArray))
        {
            pointLight->SetColor(glm::vec3(colorArray[0], colorArray[1], colorArray[2]));
            MarkSceneDirty();
        }

        // Diffuse Amount
        float diffuseAmount = pointLight->GetDiffuseAmount();
        if (ImGui::SliderFloat("Diffuse Amount", &diffuseAmount, 0.0f, 2.0f))
        {
            pointLight->SetDiffuseAmount(diffuseAmount);
            MarkSceneDirty();
        }

        // Specular Amount
        float specularAmount = pointLight->GetSpecularAmount();
        if (ImGui::SliderFloat("Specular Amount", &specularAmount, 0.0f, 2.0f))
        {
            pointLight->SetSpecularAmount(specularAmount);
            MarkSceneDirty();
        }

        // Intensity
        float intensity = pointLight->GetIntensity();
        if (ImGui::SliderFloat("Intensity", &intensity, 0.0f, 10.0f))
        {
            pointLight->SetIntensity(intensity);
            MarkSceneDirty();
        }

        // Range
        float range = pointLight->GetRange();
        if (ImGui::SliderFloat("Range", &range, 0.1f, 100.0f))
        {
            pointLight->SetRange(range);
            MarkSceneDirty();
        }
        ImGui::TextDisabled("Distance at which light fades to zero (higher = longer range)");
    }

    void EditorSystem::RenderAudioSourceInspector(std::shared_ptr<AudioSourceComponent> audioSource)
    {
        if (!audioSource)
        {
            return;
        }

        auto& resourceManager = ResourceManager::GetInstance();

        // Audio file dropdown
        std::string currentAudio = audioSource->GetAudioPath();
        if (ImGui::BeginCombo("Audio", currentAudio.empty() ? "None" : currentAudio.c_str()))
        {
            if (ImGui::Selectable("None", currentAudio.empty()))
            {
                audioSource->SetAudioPath("");
                MarkSceneDirty();
            }
            auto audioPaths = resourceManager.GetAllAudioPaths();
            for (const auto& path : audioPaths)
            {
                bool isSelected = (path == currentAudio);
                if (ImGui::Selectable(path.c_str(), isSelected))
                {
                    audioSource->SetAudioPath(path);
                    MarkSceneDirty();
                }
                if (isSelected)
                {
                    ImGui::SetItemDefaultFocus();
                }
            }
            ImGui::EndCombo();
        }

        // Volume
        float volume = audioSource->GetVolume();
        if (ImGui::SliderFloat("Volume", &volume, 0.0f, 1.0f))
        {
            audioSource->SetVolume(volume);
            MarkSceneDirty();
        }

        // Loop
        bool loop = audioSource->GetLoop();
        if (ImGui::Checkbox("Loop", &loop))
        {
            audioSource->SetLoop(loop);
            MarkSceneDirty();
        }

        // Play on Start
        bool playOnStart = audioSource->GetPlayOnStart();
        if (ImGui::Checkbox("Play on Start", &playOnStart))
        {
            audioSource->SetPlayOnStart(playOnStart);
            MarkSceneDirty();
        }

        // Use Proximity
        bool useProximity = audioSource->GetUseProximity();
        if (ImGui::Checkbox("Use Proximity", &useProximity))
        {
            audioSource->SetUseProximity(useProximity);
            MarkSceneDirty();
        }

        // Proximity settings (only show if proximity is enabled)
        if (useProximity)
        {
            // Radius
            float radius = audioSource->GetRadius();
            if (ImGui::SliderFloat("Radius", &radius, 0.1f, 100.0f))
            {
                audioSource->SetRadius(radius);
                MarkSceneDirty();
            }
            ImGui::TextDisabled("Hearing radius for proximity audio");

            // Falloff Gradient
            float falloffGradient = audioSource->GetFalloffGradient();
            if (ImGui::SliderFloat("Falloff Gradient", &falloffGradient, 0.0f, 5.0f))
            {
                audioSource->SetFalloffGradient(falloffGradient);
                MarkSceneDirty();
            }
            ImGui::TextDisabled("Volume falloff curve (1.0 = linear, >1.0 = sharp falloff)");
        }

        // Play/Stop buttons
        ImGui::Separator();
        if (audioSource->IsPlaying())
        {
            if (ImGui::Button("Stop", ImVec2(-1, 0)))
            {
                audioSource->Stop();
            }
        }
        else
        {
            if (ImGui::Button("Play", ImVec2(-1, 0)))
            {
                audioSource->Play();
            }
        }
    }

    void EditorSystem::RenderAudioListenerInspector(std::shared_ptr<AudioListenerComponent> audioListener)
    {
        if (!audioListener)
        {
            return;
        }

        ImGui::Text("AudioListener Component");
        ImGui::TextDisabled("Attach to player GameObject to hear proximity-based audio");
        ImGui::TextDisabled("Position is derived from TransformComponent");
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
                    std::string newName = std::string(nameBuffer);
                    // Prevent empty names - use default if empty
                    if (newName.empty())
                    {
                        newName = "GameObject";
                    }
                    
                    // Check for duplicate names and make unique if needed
                    auto core = m_core.lock();
                    if (core)
                    {
                        auto scene = core->GetActiveScene();
                        if (scene)
                        {
                            newName = MakeUniqueGameObjectName(scene, m_selectedGameObject, newName);
                        }
                    }
                    
                    m_selectedGameObject->SetName(newName);
                    MarkSceneDirty();
                }
                ImGui::Separator();

                // Render component list
                RenderComponentList(m_selectedGameObject);
                
                // Delete GameObject button at bottom
                ImGui::Separator();
                ImGui::Spacing();
                if (ImGui::Button("Delete GameObject", ImVec2(-1, 0)))
                {
                    auto core = m_core.lock();
                    if (core)
                    {
                        auto scene = core->GetActiveScene();
                        if (scene)
                        {
                            scene->RemoveGameObject(m_selectedGameObject);
                            m_selectedGameObject.reset();
                            MarkSceneDirty();
                        }
                    }
                }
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
                // Name editing at top
                ImGui::Text("Name:");
                char nameBuffer[256];
                strncpy_s(nameBuffer, m_selectedUIObject->GetName().c_str(), sizeof(nameBuffer) - 1);
                nameBuffer[sizeof(nameBuffer) - 1] = '\0';
                if (ImGui::InputText("##UIObjectName", nameBuffer, sizeof(nameBuffer)))
                {
                    std::string newName = std::string(nameBuffer);
                    // Prevent empty names - use default if empty
                    if (newName.empty())
                    {
                        newName = "UIObject";
                    }
                    
                    // Check for duplicate names and make unique if needed
                    auto core = m_core.lock();
                    if (core)
                    {
                        auto scene = core->GetActiveScene();
                        if (scene)
                        {
                            newName = MakeUniqueUIObjectName(scene, m_selectedUIObject, newName);
                        }
                    }
                    
                    m_selectedUIObject->SetName(newName);
                    MarkSceneDirty();
                }
                ImGui::Separator();
                
                // Render UI component list
                RenderUIComponentList(m_selectedUIObject);
                
                // Delete UIObject button at bottom
                ImGui::Separator();
                ImGui::Spacing();
                if (ImGui::Button("Delete UIObject", ImVec2(-1, 0)))
                {
                    auto core = m_core.lock();
                    if (core)
                    {
                        auto scene = core->GetActiveScene();
                        if (scene)
                        {
                            scene->RemoveUIObject(m_selectedUIObject);
                            m_selectedUIObject.reset();
                            MarkSceneDirty();
                        }
                    }
                }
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

        // Get component references for Add Component popup and rendering
        auto render = gameObject->GetComponent<RenderComponent>();
        auto camera = gameObject->GetComponent<CameraComponent>();
        auto script = gameObject->GetComponent<ScriptComponent>();
        auto boxCollider = gameObject->GetComponent<BoxColliderComponent>();
        auto rigidbody = gameObject->GetComponent<RigidbodyComponent>();
        auto playerController = gameObject->GetComponent<PlayerControllerComponent>();
        auto input = gameObject->GetComponent<InputComponent>();
        auto uniforms = gameObject->GetComponent<ShaderUniformComponent>();
        auto pointLight = gameObject->GetComponent<PointLightComponent>();
        auto audioSource = gameObject->GetComponent<AudioSourceComponent>();
        auto audioListener = gameObject->GetComponent<AudioListenerComponent>();

        // Transform Component (fully implemented, always present, can't remove)
        auto transform = gameObject->GetComponent<TransformComponent>();
        if (transform)
        {
            if (ImGui::CollapsingHeader("Transform", ImGuiTreeNodeFlags_DefaultOpen))
            {
                RenderTransformInspector(transform);
            }
        }

        // Render Component
        if (render)
        {
            if (ImGui::CollapsingHeader("Render Component"))
            {
                ImGui::PushID("RenderComponent");
                if (ImGui::Button("Remove Component", ImVec2(-1, 0)))
                {
                    RemoveComponentFromGameObject(gameObject, "RenderComponent");
                    ImGui::PopID();
                    return;
                }
                ImGui::PopID();
                RenderRenderInspector(render);
            }
        }

        // Camera Component
        if (camera)
        {
            if (ImGui::CollapsingHeader("Camera Component"))
            {
                ImGui::PushID("CameraComponent");
                if (ImGui::Button("Remove Component", ImVec2(-1, 0)))
                {
                    RemoveComponentFromGameObject(gameObject, "CameraComponent");
                    ImGui::PopID();
                    return;
                }
                ImGui::PopID();
                RenderCameraInspector(camera);
            }
        }

        // Script Component
        if (script)
        {
            if (ImGui::CollapsingHeader("Script Component"))
            {
                ImGui::PushID("ScriptComponent");
                if (ImGui::Button("Remove Component", ImVec2(-1, 0)))
                {
                    RemoveComponentFromGameObject(gameObject, "ScriptComponent");
                    ImGui::PopID();
                    return;
                }
                ImGui::PopID();
                RenderScriptInspector(script);
            }
        }

        // BoxCollider Component
        if (boxCollider)
        {
            if (ImGui::CollapsingHeader("BoxCollider Component"))
            {
                ImGui::PushID("BoxColliderComponent");
                if (ImGui::Button("Remove Component", ImVec2(-1, 0)))
                {
                    RemoveComponentFromGameObject(gameObject, "BoxColliderComponent");
                    ImGui::PopID();
                    return;
                }
                ImGui::PopID();
                RenderBoxColliderInspector(boxCollider);
            }
        }

        // Rigidbody Component
        if (rigidbody)
        {
            if (ImGui::CollapsingHeader("Rigidbody Component"))
            {
                ImGui::PushID("RigidbodyComponent");
                if (ImGui::Button("Remove Component", ImVec2(-1, 0)))
                {
                    RemoveComponentFromGameObject(gameObject, "RigidbodyComponent");
                    ImGui::PopID();
                    return;
                }
                ImGui::PopID();
                RenderRigidbodyInspector(rigidbody);
            }
        }

        // PlayerController Component
        if (playerController)
        {
            if (ImGui::CollapsingHeader("PlayerController Component"))
            {
                ImGui::PushID("PlayerControllerComponent");
                if (ImGui::Button("Remove Component", ImVec2(-1, 0)))
                {
                    RemoveComponentFromGameObject(gameObject, "PlayerControllerComponent");
                    ImGui::PopID();
                    return;
                }
                ImGui::PopID();
                ImGui::Text("PlayerController Component");
            }
        }

        // Input Component
        if (input)
        {
            if (ImGui::CollapsingHeader("Input Component"))
            {
                ImGui::PushID("InputComponent");
                if (ImGui::Button("Remove Component", ImVec2(-1, 0)))
                {
                    RemoveComponentFromGameObject(gameObject, "InputComponent");
                    ImGui::PopID();
                    return;
                }
                ImGui::PopID();
                ImGui::Text("Input Component");
            }
        }

        // ShaderUniform Component
        if (uniforms)
        {
            if (ImGui::CollapsingHeader("ShaderUniform Component"))
            {
                ImGui::PushID("ShaderUniformComponent");
                if (ImGui::Button("Remove Component", ImVec2(-1, 0)))
                {
                    RemoveComponentFromGameObject(gameObject, "ShaderUniformComponent");
                    ImGui::PopID();
                    return;
                }
                ImGui::PopID();
                ImGui::Text("ShaderUniform Component");
            }
        }

        // PointLight Component
        if (pointLight)
        {
            if (ImGui::CollapsingHeader("PointLight Component"))
            {
                ImGui::PushID("PointLightComponent");
                if (ImGui::Button("Remove Component", ImVec2(-1, 0)))
                {
                    RemoveComponentFromGameObject(gameObject, "PointLightComponent");
                    ImGui::PopID();
                    return;
                }
                ImGui::PopID();
                RenderPointLightInspector(pointLight);
            }
        }

        // AudioSource Component
        if (audioSource)
        {
            if (ImGui::CollapsingHeader("AudioSource Component"))
            {
                ImGui::PushID("AudioSourceComponent");
                if (ImGui::Button("Remove Component", ImVec2(-1, 0)))
                {
                    RemoveComponentFromGameObject(gameObject, "AudioSourceComponent");
                    ImGui::PopID();
                    return;
                }
                ImGui::PopID();
                RenderAudioSourceInspector(audioSource);
            }
        }

        // AudioListener Component
        if (audioListener)
        {
            if (ImGui::CollapsingHeader("AudioListener Component"))
            {
                ImGui::PushID("AudioListenerComponent");
                if (ImGui::Button("Remove Component", ImVec2(-1, 0)))
                {
                    RemoveComponentFromGameObject(gameObject, "AudioListenerComponent");
                    ImGui::PopID();
                    return;
                }
                ImGui::PopID();
                RenderAudioListenerInspector(audioListener);
            }
        }

        // Add Component button
        ImGui::Separator();
        if (ImGui::Button("Add Component", ImVec2(-1, 0)))
        {
            ImGui::OpenPopup("AddComponentPopup");
        }

        if (ImGui::BeginPopup("AddComponentPopup"))
        {
            // List of available component types
            std::vector<std::pair<std::string, bool>> componentTypes = {
                {"RenderComponent", render != nullptr},
                {"CameraComponent", camera != nullptr},
                {"ScriptComponent", script != nullptr},
                {"BoxColliderComponent", boxCollider != nullptr},
                {"RigidbodyComponent", rigidbody != nullptr},
                {"PlayerControllerComponent", playerController != nullptr},
                {"InputComponent", input != nullptr},
                {"ShaderUniformComponent", uniforms != nullptr},
                {"PointLightComponent", pointLight != nullptr},
                {"AudioSourceComponent", audioSource != nullptr},
                {"AudioListenerComponent", audioListener != nullptr}
            };

            for (const auto& [typeName, hasComponent] : componentTypes)
            {
                if (!hasComponent)
                {
                    if (ImGui::MenuItem(typeName.c_str()))
                    {
                        AddComponentToGameObject(gameObject, typeName);
                        ImGui::CloseCurrentPopup();
                    }
                }
            }

            ImGui::EndPopup();
        }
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

        // Anchor selection
        const char* anchorNames[] = {
            "Top Left", "Top Center", "Top Right",
            "Left Center", "Center", "Right Center",
            "Bottom Left", "Bottom Center", "Bottom Right"
        };
        int currentAnchor = static_cast<int>(transform->GetAnchor());
        if (ImGui::Combo("Anchor", &currentAnchor, anchorNames, 9))
        {
            // Use scene view size (viewport) instead of full window size
            // since UI is rendered in the viewport, not the full window
            int viewportWidth = m_sceneViewWidth > 0 ? m_sceneViewWidth : 1280;
            int viewportHeight = m_sceneViewHeight > 0 ? m_sceneViewHeight : 720;
            
            transform->SetAnchor(
                static_cast<UITransformComponent::Anchor>(currentAnchor),
                viewportWidth,
                viewportHeight
            );
            MarkSceneDirty();
        }

        // Position
        glm::vec2 position = transform->GetPosition();
        float pos[2] = { position.x, position.y };
        if (ImGui::DragFloat2("Position", pos, 1.0f))
        {
            transform->SetPosition(glm::vec2(pos[0], pos[1]));
            // Recalculate anchor with current viewport size to update offset correctly
            int viewportWidth = m_sceneViewWidth > 0 ? m_sceneViewWidth : 1280;
            int viewportHeight = m_sceneViewHeight > 0 ? m_sceneViewHeight : 720;
            transform->RecalculateAnchorOffset(viewportWidth, viewportHeight);
            MarkSceneDirty();
        }

        // Size
        glm::vec2 size = transform->GetSize();
        float sizeArr[2] = { size.x, size.y };
        if (ImGui::DragFloat2("Size", sizeArr, 1.0f))
        {
            transform->SetSize(glm::vec2(sizeArr[0], sizeArr[1]));
            MarkSceneDirty();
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
            MarkSceneDirty();
        }

        // Font selection
        auto& resourceManager = ResourceManager::GetInstance();
        std::string currentFontPath = button->GetFontPath();
        std::string previewText = currentFontPath.empty() ? "Default" : currentFontPath;
        
        if (ImGui::BeginCombo("Font", previewText.c_str()))
        {
            // Show "Default" option (empty path)
            if (ImGui::Selectable("Default", currentFontPath.empty()))
            {
                button->SetFontPath("");
                MarkSceneDirty();
                
                // Clean up unused fonts after font change
                auto core = m_core.lock();
                if (core)
                {
                    auto uiSystem = core->GetUISystem();
                    if (uiSystem)
                    {
                        uiSystem->CleanupUnusedFonts();
                    }
                }
            }
            
            // Get all available fonts
            auto fontFiles = resourceManager.GetAvailableFontFiles();
            
            // Show all available fonts
            for (const auto& fontPath : fontFiles)
            {
                bool isSelected = (fontPath == currentFontPath);
                if (ImGui::Selectable(fontPath.c_str(), isSelected))
                {
                    button->SetFontPath(fontPath);
                    MarkSceneDirty();
                    
                    // Clean up unused fonts after font change
                    auto core = m_core.lock();
                    if (core)
                    {
                        auto uiSystem = core->GetUISystem();
                        if (uiSystem)
                        {
                            uiSystem->CleanupUnusedFonts();
                        }
                    }
                }
                if (isSelected)
                {
                    ImGui::SetItemDefaultFocus();
                }
            }
            
            // Show message if no fonts are available
            if (fontFiles.empty())
            {
                ImGui::TextDisabled("No fonts available");
            }
            
            ImGui::EndCombo();
        }

        // Font size
        unsigned int fontSize = button->GetFontSize();
        int fontSizeInt = static_cast<int>(fontSize);
        if (ImGui::DragInt("Font Size", &fontSizeInt, 1.0f, 0, 200, "%d", ImGuiSliderFlags_AlwaysClamp))
        {
            if (fontSizeInt >= 0)
            {
                button->SetFontSize(static_cast<unsigned int>(fontSizeInt));
                MarkSceneDirty();
                
                // Clean up unused fonts after font size change
                auto core = m_core.lock();
                if (core)
                {
                    auto uiSystem = core->GetUISystem();
                    if (uiSystem)
                    {
                        uiSystem->CleanupUnusedFonts();
                    }
                }
            }
        }

        // Colors
        ImGui::Text("Colors:");
        
        glm::vec4 color = button->GetColor();
        float colorArray[4] = { color.r, color.g, color.b, color.a };
        if (ImGui::ColorEdit4("Color", colorArray, ImGuiColorEditFlags_AlphaBar | ImGuiColorEditFlags_AlphaPreview))
        {
            button->SetColor(glm::vec4(colorArray[0], colorArray[1], colorArray[2], colorArray[3]));
            MarkSceneDirty();
        }
        
        glm::vec4 hoverColor = button->GetHoverColor();
        float hoverColorArray[4] = { hoverColor.r, hoverColor.g, hoverColor.b, hoverColor.a };
        if (ImGui::ColorEdit4("Hover Color", hoverColorArray, ImGuiColorEditFlags_AlphaBar | ImGuiColorEditFlags_AlphaPreview))
        {
            button->SetHoverColor(glm::vec4(hoverColorArray[0], hoverColorArray[1], hoverColorArray[2], hoverColorArray[3]));
            MarkSceneDirty();
        }
        
        glm::vec4 pressedColor = button->GetPressedColor();
        float pressedColorArray[4] = { pressedColor.r, pressedColor.g, pressedColor.b, pressedColor.a };
        if (ImGui::ColorEdit4("Pressed Color", pressedColorArray, ImGuiColorEditFlags_AlphaBar | ImGuiColorEditFlags_AlphaPreview))
        {
            button->SetPressedColor(glm::vec4(pressedColorArray[0], pressedColorArray[1], pressedColorArray[2], pressedColorArray[3]));
            MarkSceneDirty();
        }

        // Text color
        ImGui::Separator();
        ImGui::Text("Text Color:");
        glm::vec4 textColor = button->GetTextColor();
        float textColorArray[4] = { textColor.r, textColor.g, textColor.b, textColor.a };
        if (ImGui::ColorEdit4("Text Color", textColorArray, ImGuiColorEditFlags_AlphaBar | ImGuiColorEditFlags_AlphaPreview))
        {
            button->SetTextColor(glm::vec4(textColorArray[0], textColorArray[1], textColorArray[2], textColorArray[3]));
            MarkSceneDirty();
        }

        // Script selection
        ImGui::Separator();
        ImGui::Text("Script:");
        auto& scriptRegistry = ScriptRegistry::GetInstance();
        std::string currentScript = button->GetScriptTypeName();
        previewText = currentScript.empty() ? "None" : currentScript;
        
        if (ImGui::BeginCombo("Button Script", previewText.c_str()))
        {
            // Always show "None" option to clear the script
            if (ImGui::Selectable("None", currentScript.empty()))
            {
                button->SetScriptTypeName("");
                MarkSceneDirty();
            }
            
            // Get all available scripts from ScriptRegistry
            auto scriptNames = scriptRegistry.GetAllScriptNames();
            
            // Show all available scripts
            for (const auto& name : scriptNames)
            {
                bool isSelected = (name == currentScript);
                if (ImGui::Selectable(name.c_str(), isSelected))
                {
                    button->SetScriptTypeName(name);
                    MarkSceneDirty();
                }
                if (isSelected)
                {
                    ImGui::SetItemDefaultFocus();
                }
            }
            
            // Show message if no scripts are available
            if (scriptNames.empty())
            {
                ImGui::TextDisabled("No scripts available");
            }
            
            ImGui::EndCombo();
        }
    }

    void EditorSystem::RenderUITextInspector(std::shared_ptr<UITextComponent> text)
    {
        if (!text)
        {
            return;
        }

        ImGui::Text("UIText");

        // Text content
        std::string textContent = text->GetText();
        char textBuffer[256];
        strncpy_s(textBuffer, textContent.c_str(), sizeof(textBuffer) - 1);
        textBuffer[sizeof(textBuffer) - 1] = '\0';
        if (ImGui::InputText("Text", textBuffer, sizeof(textBuffer)))
        {
            text->SetText(std::string(textBuffer));
            MarkSceneDirty();
        }

        // Font selection
        auto& resourceManager = ResourceManager::GetInstance();
        std::string currentFontPath = text->GetFontPath();
        std::string previewText = currentFontPath.empty() ? "Default" : currentFontPath;
        
        if (ImGui::BeginCombo("Font", previewText.c_str()))
        {
            // Show "Default" option (empty path)
            if (ImGui::Selectable("Default", currentFontPath.empty()))
            {
                text->SetFontPath("");
                MarkSceneDirty();
                
                // Clean up unused fonts after font change
                auto core = m_core.lock();
                if (core)
                {
                    auto uiSystem = core->GetUISystem();
                    if (uiSystem)
                    {
                        uiSystem->CleanupUnusedFonts();
                    }
                }
            }
            
            // Get all available fonts
            auto fontFiles = resourceManager.GetAvailableFontFiles();
            
            // Show all available fonts
            for (const auto& fontPath : fontFiles)
            {
                bool isSelected = (fontPath == currentFontPath);
                if (ImGui::Selectable(fontPath.c_str(), isSelected))
                {
                    text->SetFontPath(fontPath);
                    MarkSceneDirty();
                    
                    // Clean up unused fonts after font change
                    auto core = m_core.lock();
                    if (core)
                    {
                        auto uiSystem = core->GetUISystem();
                        if (uiSystem)
                        {
                            uiSystem->CleanupUnusedFonts();
                        }
                    }
                }
                if (isSelected)
                {
                    ImGui::SetItemDefaultFocus();
                }
            }
            
            // Show message if no fonts are available
            if (fontFiles.empty())
            {
                ImGui::TextDisabled("No fonts available");
            }
            
            ImGui::EndCombo();
        }

        // Font size
        unsigned int fontSize = text->GetFontSize();
        int fontSizeInt = static_cast<int>(fontSize);
        if (ImGui::DragInt("Font Size", &fontSizeInt, 1.0f, 0, 200, "%d", ImGuiSliderFlags_AlwaysClamp))
        {
            if (fontSizeInt >= 0)
            {
                text->SetFontSize(static_cast<unsigned int>(fontSizeInt));
                MarkSceneDirty();
                
                // Clean up unused fonts after font size change
                auto core = m_core.lock();
                if (core)
                {
                    auto uiSystem = core->GetUISystem();
                    if (uiSystem)
                    {
                        uiSystem->CleanupUnusedFonts();
                    }
                }
            }
        }

        // Color
        glm::vec4 color = text->GetColor();
        float colorArray[4] = { color.r, color.g, color.b, color.a };
        if (ImGui::ColorEdit4("Color", colorArray, ImGuiColorEditFlags_AlphaBar | ImGuiColorEditFlags_AlphaPreview))
        {
            text->SetColor(glm::vec4(colorArray[0], colorArray[1], colorArray[2], colorArray[3]));
            MarkSceneDirty();
        }
    }

    void EditorSystem::RenderUIComponentList(UIObjectPtr uiObject)
    {
        if (!uiObject)
        {
            return;
        }

        // UITransform Component (fully implemented, always present, can't remove)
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
                ImGui::PushID("UIButtonComponent");
                if (ImGui::Button("Remove Component", ImVec2(-1, 0)))
                {
                    RemoveComponentFromUIObject(uiObject, "UIButtonComponent");
                    ImGui::PopID();
                    return;
                }
                ImGui::PopID();
                RenderUIButtonInspector(button);
            }
        }

        // UIText Component (display and edit)
        auto text = uiObject->GetComponent<UITextComponent>();
        if (text)
        {
            if (ImGui::CollapsingHeader("UIText Component"))
            {
                ImGui::PushID("UITextComponent");
                if (ImGui::Button("Remove Component", ImVec2(-1, 0)))
                {
                    RemoveComponentFromUIObject(uiObject, "UITextComponent");
                    ImGui::PopID();
                    return;
                }
                ImGui::PopID();
                RenderUITextInspector(text);
            }
        }

        // Add Component button
        ImGui::Separator();
        if (ImGui::Button("Add Component", ImVec2(-1, 0)))
        {
            ImGui::OpenPopup("AddUIComponentPopup");
        }

        if (ImGui::BeginPopup("AddUIComponentPopup"))
        {
            // List of available UI component types
            if (!button)
            {
                if (ImGui::MenuItem("UIButtonComponent"))
                {
                    AddComponentToUIObject(uiObject, "UIButtonComponent");
                    ImGui::CloseCurrentPopup();
                }
            }
            
            if (!text)
            {
                if (ImGui::MenuItem("UITextComponent"))
                {
                    AddComponentToUIObject(uiObject, "UITextComponent");
                    ImGui::CloseCurrentPopup();
                }
            }

            ImGui::EndPopup();
        }
    }

    void EditorSystem::AddComponentToGameObject(GameObjectPtr gameObject, const std::string& componentType)
    {
        if (!gameObject)
        {
            return;
        }

        if (componentType == "RenderComponent")
        {
            gameObject->AddComponent<RenderComponent>();
        }
        else if (componentType == "CameraComponent")
        {
            gameObject->AddComponent<CameraComponent>();
        }
        else if (componentType == "ScriptComponent")
        {
            gameObject->AddComponent<ScriptComponent>();
        }
        else if (componentType == "BoxColliderComponent")
        {
            gameObject->AddComponent<BoxColliderComponent>();
        }
        else if (componentType == "RigidbodyComponent")
        {
            gameObject->AddComponent<RigidbodyComponent>();
        }
        else if (componentType == "PlayerControllerComponent")
        {
            gameObject->AddComponent<PlayerControllerComponent>();
        }
        else if (componentType == "InputComponent")
        {
            gameObject->AddComponent<InputComponent>();
        }
        else if (componentType == "ShaderUniformComponent")
        {
            gameObject->AddComponent<ShaderUniformComponent>();
        }
        else if (componentType == "PointLightComponent")
        {
            gameObject->AddComponent<PointLightComponent>();
        }
        else if (componentType == "AudioSourceComponent")
        {
            gameObject->AddComponent<AudioSourceComponent>();
        }
        else if (componentType == "AudioListenerComponent")
        {
            gameObject->AddComponent<AudioListenerComponent>();
        }

        MarkSceneDirty();
    }

    void EditorSystem::RemoveComponentFromGameObject(GameObjectPtr gameObject, const std::string& componentType)
    {
        if (!gameObject)
        {
            return;
        }

        if (componentType == "RenderComponent")
        {
            gameObject->RemoveComponent<RenderComponent>();
        }
        else if (componentType == "CameraComponent")
        {
            gameObject->RemoveComponent<CameraComponent>();
        }
        else if (componentType == "ScriptComponent")
        {
            gameObject->RemoveComponent<ScriptComponent>();
        }
        else if (componentType == "BoxColliderComponent")
        {
            gameObject->RemoveComponent<BoxColliderComponent>();
        }
        else if (componentType == "RigidbodyComponent")
        {
            gameObject->RemoveComponent<RigidbodyComponent>();
        }
        else if (componentType == "PlayerControllerComponent")
        {
            gameObject->RemoveComponent<PlayerControllerComponent>();
        }
        else if (componentType == "InputComponent")
        {
            gameObject->RemoveComponent<InputComponent>();
        }
        else if (componentType == "ShaderUniformComponent")
        {
            gameObject->RemoveComponent<ShaderUniformComponent>();
        }
        else if (componentType == "PointLightComponent")
        {
            gameObject->RemoveComponent<PointLightComponent>();
        }
        else if (componentType == "AudioSourceComponent")
        {
            gameObject->RemoveComponent<AudioSourceComponent>();
        }
        else if (componentType == "AudioListenerComponent")
        {
            gameObject->RemoveComponent<AudioListenerComponent>();
        }

        MarkSceneDirty();
    }

    void EditorSystem::AddComponentToUIObject(UIObjectPtr uiObject, const std::string& componentType)
    {
        if (!uiObject)
        {
            return;
        }

        if (componentType == "UIButtonComponent")
        {
            uiObject->AddComponent<UIButtonComponent>();
            
            // Set initial position to 0,0 with BottomLeft anchor for new buttons
            auto transform = uiObject->GetComponent<UITransformComponent>();
            if (transform)
            {
                auto core = m_core.lock();
                if (core)
                {
                    int viewportWidth = m_sceneViewWidth > 0 ? m_sceneViewWidth : 1280;
                    int viewportHeight = m_sceneViewHeight > 0 ? m_sceneViewHeight : 720;
                    
                    // Get window size as fallback
                    auto windowSystem = core->GetWindowSystem();
                    if (windowSystem && viewportWidth <= 0)
                    {
                        viewportWidth = windowSystem->GetWidth();
                        viewportHeight = windowSystem->GetHeight();
                    }
                    
                    if (viewportWidth > 0 && viewportHeight > 0)
                    {
                        transform->SetPosition(glm::vec2(0.0f, 0.0f));
                        transform->SetAnchor(UITransformComponent::Anchor::BottomLeft, viewportWidth, viewportHeight);
                    }
                }
            }
            
            // Ensure UIObject is added to UISystem immediately so it appears in editor view
            auto core = m_core.lock();
            if (core)
            {
                auto uiSystem = core->GetUISystem();
                if (uiSystem && uiSystem->IsInitialized())
                {
                    // Check if UIObject is already in UISystem
                    const auto& uiObjects = uiSystem->GetUIObjects();
                    bool alreadyAdded = false;
                    for (const auto& existing : uiObjects)
                    {
                        if (existing.get() == uiObject.get())
                        {
                            alreadyAdded = true;
                            break;
                        }
                    }
                    
                    // Add to UISystem if not already there
                    if (!alreadyAdded)
                    {
                        uiSystem->AddUIObject(uiObject);
                        // Ensure UIObject is started so components are initialized
                        // Start() is safe to call multiple times (checks m_started internally)
                        uiObject->Start();
                    }
                }
            }
        }
        else if (componentType == "UITextComponent")
        {
            uiObject->AddComponent<UITextComponent>();
            
            // Set initial position to 0,0 with BottomLeft anchor for new text components
            auto transform = uiObject->GetComponent<UITransformComponent>();
            if (transform)
            {
                auto core = m_core.lock();
                if (core)
                {
                    int viewportWidth = m_sceneViewWidth > 0 ? m_sceneViewWidth : 1280;
                    int viewportHeight = m_sceneViewHeight > 0 ? m_sceneViewHeight : 720;
                    
                    // Get window size as fallback
                    auto windowSystem = core->GetWindowSystem();
                    if (windowSystem && viewportWidth <= 0)
                    {
                        viewportWidth = windowSystem->GetWidth();
                        viewportHeight = windowSystem->GetHeight();
                    }
                    
                    if (viewportWidth > 0 && viewportHeight > 0)
                    {
                        transform->SetPosition(glm::vec2(0.0f, 0.0f));
                        transform->SetAnchor(UITransformComponent::Anchor::BottomLeft, viewportWidth, viewportHeight);
                    }
                }
            }
            
            // Ensure UIObject is added to UISystem immediately so it appears in editor view
            auto core = m_core.lock();
            if (core)
            {
                auto uiSystem = core->GetUISystem();
                if (uiSystem && uiSystem->IsInitialized())
                {
                    // Check if UIObject is already in UISystem
                    const auto& uiObjects = uiSystem->GetUIObjects();
                    bool alreadyAdded = false;
                    for (const auto& existing : uiObjects)
                    {
                        if (existing.get() == uiObject.get())
                        {
                            alreadyAdded = true;
                            break;
                        }
                    }
                    
                    // Add to UISystem if not already there
                    if (!alreadyAdded)
                    {
                        uiSystem->AddUIObject(uiObject);
                        // Ensure UIObject is started so components are initialized
                        uiObject->Start();
                    }
                }
            }
        }

        MarkSceneDirty();
    }

    void EditorSystem::RemoveComponentFromUIObject(UIObjectPtr uiObject, const std::string& componentType)
    {
        if (!uiObject)
        {
            return;
        }

        if (componentType == "UIButtonComponent")
        {
            uiObject->RemoveComponent<UIButtonComponent>();
        }
        else if (componentType == "UITextComponent")
        {
            uiObject->RemoveComponent<UITextComponent>();
        }

        MarkSceneDirty();
    }

    void EditorSystem::MarkSceneDirty()
    {
        m_sceneIsDirty = true;
    }
    
    std::string EditorSystem::MakeUniqueGameObjectName(ScenePtr scene, GameObjectPtr excludeObject, const std::string& baseName) const
    {
        if (!scene)
        {
            return baseName;
        }
        
        const auto& gameObjects = scene->GetGameObjects();
        std::string candidateName = baseName;
        int suffix = 0;
        
        // Check if base name is already unique (excluding the object being renamed)
        bool isUnique = true;
        for (const auto& gameObject : gameObjects)
        {
            if (gameObject && gameObject->IsAlive() && 
                gameObject.get() != excludeObject.get() && 
                gameObject->GetName() == candidateName)
            {
                isUnique = false;
                break;
            }
        }
        
        if (isUnique)
        {
            return candidateName;
        }
        
        // Find first available name by appending suffix
        while (true)
        {
            suffix++;
            candidateName = baseName + "_" + std::to_string(suffix);
            
            bool nameExists = false;
            for (const auto& gameObject : gameObjects)
            {
                if (gameObject && gameObject->IsAlive() && 
                    gameObject.get() != excludeObject.get() && 
                    gameObject->GetName() == candidateName)
                {
                    nameExists = true;
                    break;
                }
            }
            
            if (!nameExists)
            {
                return candidateName;
            }
        }
    }
    
    std::string EditorSystem::MakeUniqueUIObjectName(ScenePtr scene, UIObjectPtr excludeObject, const std::string& baseName) const
    {
        if (!scene)
        {
            return baseName;
        }
        
        const auto& uiObjects = scene->GetUIObjects();
        std::string candidateName = baseName;
        int suffix = 0;
        
        // Check if base name is already unique (excluding the object being renamed)
        bool isUnique = true;
        for (const auto& uiObject : uiObjects)
        {
            if (uiObject && uiObject->IsAlive() && 
                uiObject.get() != excludeObject.get() && 
                uiObject->GetName() == candidateName)
            {
                isUnique = false;
                break;
            }
        }
        
        if (isUnique)
        {
            return candidateName;
        }
        
        // Find first available name by appending suffix
        while (true)
        {
            suffix++;
            candidateName = baseName + "_" + std::to_string(suffix);
            
            bool nameExists = false;
            for (const auto& uiObject : uiObjects)
            {
                if (uiObject && uiObject->IsAlive() && 
                    uiObject.get() != excludeObject.get() && 
                    uiObject->GetName() == candidateName)
                {
                    nameExists = true;
                    break;
                }
            }
            
            if (!nameExists)
            {
                return candidateName;
            }
        }
    }

    GameObjectPtr EditorSystem::DuplicateGameObject(GameObjectPtr source)
    {
        if (!source || !source->IsAlive()) return nullptr;

        auto core = m_core.lock();
        if (!core) return nullptr;

        auto scene = core->GetActiveScene();
        if (!scene) return nullptr;

        return DuplicateGameObjectRecursive(scene, source, nullptr);
    }

    GameObjectPtr EditorSystem::DuplicateGameObjectRecursive(ScenePtr scene, GameObjectPtr source, GameObjectPtr newParent)
    {
        if (!scene || !source || !source->IsAlive()) return nullptr;

        std::string uniqueName = MakeUniqueGameObjectName(scene, nullptr, source->GetName() + "_Copy");
        auto duplicated = scene->CreateGameObject();
        duplicated->SetName(uniqueName);

        if (newParent)
        {
            duplicated->SetParent(newParent);
        }

        // Copy TransformComponent
        if (auto srcTransform = source->GetComponent<TransformComponent>())
        {
            auto dstTransform = duplicated->GetComponent<TransformComponent>();
            if (dstTransform)
            {
                dstTransform->SetPosition(srcTransform->GetPosition());
                dstTransform->SetRotation(srcTransform->GetRotation());
                dstTransform->SetScale(srcTransform->GetScale());
            }
        }

        // Copy RenderComponent
        if (auto srcRender = source->GetComponent<RenderComponent>())
        {
            auto dstRender = duplicated->AddComponent<RenderComponent>();
            if (!srcRender->GetModelPath().empty()) dstRender->SetModel(srcRender->GetModelPath());
            if (!srcRender->GetTexturePath().empty()) dstRender->SetTexture(srcRender->GetTexturePath());
            if (!srcRender->GetShaderName().empty()) dstRender->SetShaderName(srcRender->GetShaderName());
            dstRender->SetTransparent(srcRender->IsTransparent());
            dstRender->SetEditorOnly(srcRender->IsEditorOnly());
            dstRender->SetTextureTilingEnabled(srcRender->IsTextureTilingEnabled());
            dstRender->SetTextureTilingScale(srcRender->GetTextureTilingScale());
            dstRender->SetTextureFilter(srcRender->GetTextureFilter());
            dstRender->SetDisableBackfaceCulling(srcRender->IsBackfaceCullingDisabled());
        }

        // Copy CameraComponent
        if (auto srcCamera = source->GetComponent<CameraComponent>())
        {
            auto dstCamera = duplicated->AddComponent<CameraComponent>(
                CameraComponent::STATIC, srcCamera->GetFOV(),
                srcCamera->GetNearPlane(), srcCamera->GetFarPlane()
            );
            dstCamera->SetControlMode(srcCamera->GetControlMode());
            dstCamera->SetLookAt(srcCamera->GetLookAt());
            dstCamera->SetUpVector(srcCamera->GetUp());
        }

        // Copy ScriptComponent
        if (auto srcScript = source->GetComponent<ScriptComponent>())
        {
            auto dstScript = duplicated->AddComponent<ScriptComponent>();
            if (!srcScript->GetScriptTypeName().empty())
            {
                dstScript->SetScriptTypeName(srcScript->GetScriptTypeName());
            }
        }

        // Copy BoxColliderComponent
        if (auto srcCollider = source->GetComponent<BoxColliderComponent>())
        {
            auto dstCollider = duplicated->AddComponent<BoxColliderComponent>(
                srcCollider->GetCenterOffset(), srcCollider->GetHalfExtents()
            );
            dstCollider->SetIsTrigger(srcCollider->IsTrigger());
        }

        // Copy RigidbodyComponent
        if (auto srcRigidbody = source->GetComponent<RigidbodyComponent>())
        {
            auto dstRigidbody = duplicated->AddComponent<RigidbodyComponent>(
                srcRigidbody->GetMass(), srcRigidbody->GetUseGravity()
            );
            dstRigidbody->SetInitialVelocity(srcRigidbody->GetInitialVelocity());
            dstRigidbody->SetRestitution(srcRigidbody->GetRestitution());
            dstRigidbody->SetFriction(srcRigidbody->GetFriction());
        }

        // Copy ShaderUniformComponent
        if (auto srcUniforms = source->GetComponent<ShaderUniformComponent>())
        {
            auto dstUniforms = duplicated->AddComponent<ShaderUniformComponent>();
            dstUniforms->SetShaderName(srcUniforms->GetShaderName());
        }

        // Copy PointLightComponent
        if (auto srcPointLight = source->GetComponent<PointLightComponent>())
        {
            auto dstPointLight = duplicated->AddComponent<PointLightComponent>();
            dstPointLight->SetColor(srcPointLight->GetColor());
            dstPointLight->SetDiffuseAmount(srcPointLight->GetDiffuseAmount());
            dstPointLight->SetSpecularAmount(srcPointLight->GetSpecularAmount());
            dstPointLight->SetIntensity(srcPointLight->GetIntensity());
            dstPointLight->SetRange(srcPointLight->GetRange());
        }

        // Recursively duplicate all children, preserving hierarchy and order
        for (const auto& child : source->GetChildren())
        {
            if (child && child->IsAlive())
            {
                DuplicateGameObjectRecursive(scene, child, duplicated);
            }
        }

        return duplicated;
    }

    void EditorSystem::HandleGameObjectSelection(GameObjectPtr gameObject)
    {
        if (m_waitingForChildSelection)
        {
            m_pendingChildObject = gameObject;
            m_waitingForChildSelection = false;
            m_waitingForParentSelection = true;
            m_selectedGameObject = gameObject;
            m_selectedUIObject.reset();
        }
        else if (m_waitingForParentSelection)
        {
            if (m_pendingChildObject && m_pendingChildObject.get() != gameObject.get() &&
                m_pendingChildObject->IsAlive() && gameObject->IsAlive())
            {
                try
                {
                    m_pendingChildObject->SetParent(gameObject);
                    MarkSceneDirty();
                }
                catch (const std::exception& e)
                {
                    std::cerr << "Error setting parent: " << e.what() << std::endl;
                }
            }
            m_pendingChildObject.reset();
            m_waitingForParentSelection = false;
            m_selectedGameObject = gameObject;
            m_selectedUIObject.reset();
        }
        else
        {
            m_selectedGameObject = (m_selectedGameObject.get() == gameObject.get()) ? nullptr : gameObject;
            m_selectedUIObject.reset();
        }
    }
}
