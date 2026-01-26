#include "EditorSystem.h"
#include "WindowSystem.h"
#include "RenderSystem.h"
#include "TransformComponent.h"
#include <SDL2/SDL.h>
#include "UITransformComponent.h"
#include "UIButtonComponent.h"
#include "UITextComponent.h"
#include "RenderComponent.h"
#include "Texture.h"
#include "CameraComponent.h"
#include "ScriptComponent.h"
#include "BoxColliderComponent.h"
#include "RigidbodyComponent.h"
#include "InputComponent.h"
#include "ShaderUniformComponent.h"
#include "PointLightComponent.h"
#include "AudioSourceComponent.h"
#include "AudioListenerComponent.h"
#include "RenderTexture.h"
#include "PostProcessingSystem.h"
#include "UISystem.h"
#include "SceneSerializer.h"
#include "LoadedScene.h"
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
            std::cerr << "EditorSystem::Initialize: windowSystem is null" << std::endl;
            return false;
        }

        // initialize imGui 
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
            std::cerr << "EditorSystem::Initialize: Failed to make Opengl context current: " << SDL_GetError() << std::endl;
            return false;
        }

        // setup ImGui context
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

        // setup ImGui style
        ImGui::StyleColorsDark();

        // initialize imGui for SDL2 and OpenGL3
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

        // editor camera
        m_editorCamera->SetAspectRatio(windowSystem->GetAspectRatio());
        m_editorCamera->SetFOV(45.0f);
        m_editorCamera->SetNearFar(0.1f, 1000.0f);

        m_initialized = true;
        std::cout << "EditorSystem initalized successfully" << std::endl;
        return true;
    }

    void EditorSystem::Shutdown()
    {
        // Unlock mouse if locked
        SDL_SetRelativeMouseMode(SDL_FALSE);
        
        // cleanup UI render texture
        if (m_uiRenderTexture)
        {
            m_uiRenderTexture->Cleanup();
            m_uiRenderTexture.reset();
        }
        
        // only shutdown if initialized
        if (m_initialized)
        {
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
            // unlock mouse and reset camera control when not in editor mode
            SDL_SetRelativeMouseMode(SDL_FALSE);
            m_cameraControlActive = false;
            return;
        }

        // Only handle editor camera if in gameobject mode, not in UIObject view mode
        if (m_hierarchyMode == HierarchyMode::UIObjects)
        {
            if (m_cameraControlActive)
            {
                SDL_SetRelativeMouseMode(SDL_FALSE);
                m_cameraControlActive = false;
            }
            
            // update UIObjects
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

        // Update input state for editor camera
        // use ImGui IO for keyboard/mouse inputs for editor camera, more reliable than using , my input manager
        ImGuiIO& io = ImGui::GetIO();
        
        m_rightMouseDown = io.MouseDown[1];
        
        m_justStartedRightClick = m_rightMouseDown && !m_wasRightMouseDown;
        
        // lock mouse when rightclicking on scene view, keep locked until right mouse is released
        bool shouldStartCameraControl = m_sceneViewHovered && m_rightMouseDown && !m_cameraControlActive;
        
        m_justLockedMouse = false;
        if (shouldStartCameraControl)
        {
            
            m_cameraControlActive = true;
            SDL_SetRelativeMouseMode(SDL_TRUE);
            m_justLockedMouse = true;
            m_framesSinceMouseLock = 0;

            // clears relative mouse state straight after locking to prevent jumping camera view when rightclicking
            int dummyX, dummyY;
            SDL_GetRelativeMouseState(&dummyX, &dummyY);  
            
            m_mouseDeltaX = 0.0f;
            m_mouseDeltaY = 0.0f;
        }
        else if (!m_rightMouseDown && m_cameraControlActive)
        {
            // right mouse release, end camera contorl
            m_cameraControlActive = false;
            SDL_SetRelativeMouseMode(SDL_FALSE);
            m_framesSinceMouseLock = 0; 
        }
        else if (m_cameraControlActive)
        {
            // Camera control is active
            SDL_SetRelativeMouseMode(SDL_TRUE);
            m_framesSinceMouseLock++;
        }
        
        // update previous frame's state
        m_wasRightMouseDown = m_rightMouseDown;
        m_wasSceneViewHovered = m_sceneViewHovered;
        
        // Get mouse motion when camera control is active 
        if (m_cameraControlActive)
        {
            if (m_justLockedMouse)
            {
                // dont read on first frame to prevent jump in view
                m_mouseDeltaX = 0.0f;
                m_mouseDeltaY = 0.0f;
                m_justLockedMouse = false;
            }
            else
            {
                int relX, relY;
                SDL_GetRelativeMouseState(&relX, &relY);
                m_mouseDeltaX = static_cast<float>(relX);
                m_mouseDeltaY = static_cast<float>(relY);
            }
        }
        else
        {
            m_mouseDeltaX = 0.0f;
            m_mouseDeltaY = 0.0f;
        }

        // Get keyboard state from ImGui IO for editor camera movement
        bool wPressed = false;
        bool aPressed = false;
        bool sPressed = false;
        bool dPressed = false;
        bool qPressed = false;
        bool ePressed = false;
        bool shiftPressed = false;

        if (m_cameraControlActive)
        {
            wPressed = io.KeysDown[ImGuiKey_W];
            aPressed = io.KeysDown[ImGuiKey_A];
            sPressed = io.KeysDown[ImGuiKey_S];
            dPressed = io.KeysDown[ImGuiKey_D];
            qPressed = io.KeysDown[ImGuiKey_Q];
            ePressed = io.KeysDown[ImGuiKey_E];
            shiftPressed = io.KeyShift;
        }

        // Update editor camera movement when view window is engaged
        if (m_cameraControlActive)
        {
            m_editorCamera->Update(deltaTime, m_rightMouseDown, m_mouseDeltaX, m_mouseDeltaY, wPressed, aPressed, sPressed, dPressed, qPressed, ePressed, shiftPressed);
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

        // Create main window for editor panels
        ImGuiViewport* viewport = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(viewport->Pos);
        ImGui::SetNextWindowSize(viewport->Size);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
        ImGuiWindowFlags window_flags = ImGuiWindowFlags_MenuBar
            | ImGuiWindowFlags_NoTitleBar 
            | ImGuiWindowFlags_NoCollapse 
            | ImGuiWindowFlags_NoResize
            | ImGuiWindowFlags_NoMove 
            | ImGuiWindowFlags_NoBringToFrontOnFocus 
            | ImGuiWindowFlags_NoNavFocus;

        ImGui::Begin("Editor", nullptr, window_flags); 
        ImGui::PopStyleVar(2);

        RenderMenuBar();
        
        // panels
        float hierarchyWidth = 250.0f;
        float inspectorWidth = 300.0f;
        float sceneViewWidth = ImGui::GetContentRegionAvail().x - hierarchyWidth - inspectorWidth;
        
        // hierarchy panel (left)
        ImGui::BeginChild("HierarchyPanel", ImVec2(hierarchyWidth, 0), true);
        
        // display current scene name at the top
        std::string sceneName = "...";
        if (!m_currentSceneFilePath.empty())
        {
            std::filesystem::path scenePath(m_currentSceneFilePath);
            sceneName = scenePath.stem().string(); 
            if (sceneName.empty())
            {
                sceneName = "...";
            }
        }
        
        // display scene name with styling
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

        // file dialog handling
        if (m_showOpenSceneDialog)
        {
            ImGui::OpenPopup("Open Scene");
            m_showOpenSceneDialog = false;
        }
        if (ImGui::BeginPopupModal("Open Scene", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
        {
            ImGui::SetWindowSize(ImVec2(600, 200), ImGuiCond_FirstUseEver);
            
            // scene selection dropdown
            auto& resourceManager = ResourceManager::GetInstance();
            auto scenePaths = resourceManager.GetAllScenePaths();
            
            static int selectedSceneIndex = -1;
            std::string currentSelection = selectedSceneIndex >= 0 && selectedSceneIndex < static_cast<int>(scenePaths.size()) ? scenePaths[selectedSceneIndex] : "";
            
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
                    // only allow opening if a scene is selected
                    if (selectedSceneIndex >= 0 && selectedSceneIndex < static_cast<int>(scenePaths.size()))
                    {
                        std::string filePath = scenePaths[selectedSceneIndex];
                        
                        auto scene = SceneSerializer::DeserializeScene(filePath, core->GetWeakCore());
                        if (scene)
                        {
                            core->SetActiveScene(scene);
                            m_currentSceneFilePath = filePath;
                            // update LoadedScene file path 
                            auto loadedScene = std::dynamic_pointer_cast<LoadedScene>(scene);
                            if (loadedScene)
                            {
                                loadedScene->SetSceneFilePath(filePath);
                            }

                            m_sceneIsDirty = false;
                            m_selectedGameObject.reset();
                            m_selectedUIObject.reset();
                            selectedSceneIndex = -1; 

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
                        // append .scene extension if not present
                        if (filePath.find(".scene") == std::string::npos)
                        {
                            filePath += ".scene";
                        }
                        
                        if (SceneSerializer::SerializeScene(scene, filePath))
                        {
                            m_currentSceneFilePath = filePath;

                            auto loadedScene = std::dynamic_pointer_cast<LoadedScene>(scene);
                            if (loadedScene)
                            {
                                loadedScene->SetSceneFilePath(filePath);
                            }
                            m_sceneIsDirty = false;
                            // check run game after save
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
                        // append .scene extension if not present
                        if (filePath.find(".scene") == std::string::npos)
                        {
                            filePath += ".scene";
                        }
                        
                        if (SceneSerializer::SerializeScene(scene, filePath))
                        {
                            m_currentSceneFilePath = filePath;

                            auto loadedScene = std::dynamic_pointer_cast<LoadedScene>(scene);
                            if (loadedScene)
                            {
                                loadedScene->SetSceneFilePath(filePath);
                            }
                            m_sceneIsDirty = false;
                            
                            // Add the scene to ResourceManager scene list if it a new scene
                            auto& resourceManager = ResourceManager::GetInstance();
                            resourceManager.AddScenePath(filePath);
                            
                            // perform pending action after save
                            if (m_pendingRunGameAfterSave)
                            {
                                m_requestRunGame = true;
                                m_pendingRunGameAfterSave = false;
                            }
                            else if (m_pendingNewScene)
                            {
                                // Create new scene after save
                                auto newScene = std::make_shared<LoadedScene>(core->GetWeakCore(), "");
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

        // handle error dialog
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

        // unsaved changes dialog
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
                            // pre fill save as with assets/scenes/
                            m_showSaveSceneAsDialog = true;
                            strncpy_s(m_fileDialogBuffer, "assets/scenes/", sizeof(m_fileDialogBuffer) - 1);
                            m_fileDialogBuffer[sizeof(m_fileDialogBuffer) - 1] = '\0';
                        }
                        else
                        {
                            if (SceneSerializer::SerializeScene(scene, m_currentSceneFilePath))
                            {
                                m_sceneIsDirty = false;
  
                                if (m_pendingRunGameAfterSave)
                                {
                                    m_requestRunGame = true;
                                    m_pendingRunGameAfterSave = false;
                                }
                                else if (m_pendingNewScene)
                                {
                                    auto newScene = std::make_shared<LoadedScene>(core->GetWeakCore(), "");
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
                        auto newScene = std::make_shared<LoadedScene>(core->GetWeakCore(), "");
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

        // render ImGui
        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    }

    void EditorSystem::RenderMenuBar()
    {
        if (ImGui::BeginMenuBar())
        {
            if (ImGui::BeginMenu("Engine"))
            {
                if (ImGui::MenuItem("Exit"))
                {
                    auto core = m_core.lock();
                    if (core)
                    {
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
                            // Create empty scene
                            auto newScene = std::make_shared<LoadedScene>(core->GetWeakCore(), "");
                            core->SetActiveScene(newScene);
                            newScene->Setup(); 
                            m_currentSceneFilePath = "";
                            m_sceneIsDirty = false;
   
                            m_selectedGameObject.reset();
                            m_selectedUIObject.reset();
                            std::cout << "New Scene created" << std::endl;
                        }
                    }
                }
                if (ImGui::MenuItem("Open Scene"))
                {
                    // check for unsaved changes
                    if (m_sceneIsDirty)
                    {
                        m_showUnsavedChangesDialog = true;
                        m_pendingOpenScene = true;
                        m_pendingNewScene = false;
                    }
                    else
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
                            if (m_currentSceneFilePath.empty())
                            {
                                auto loadedScene = std::dynamic_pointer_cast<LoadedScene>(scene);
                                if (loadedScene && !loadedScene->GetSceneFilePath().empty())
                                {
                                    m_currentSceneFilePath = loadedScene->GetSceneFilePath();
                                }
                            }
                            
                            if (m_currentSceneFilePath.empty())
                            {
                                m_showSaveSceneAsDialog = true;
                                strncpy_s(m_fileDialogBuffer, "assets/scenes/", sizeof(m_fileDialogBuffer) - 1);
                                m_fileDialogBuffer[sizeof(m_fileDialogBuffer) - 1] = '\0';
                            }
                            else
                            {
                                // save to current filepath
                                if (SceneSerializer::SerializeScene(scene, m_currentSceneFilePath))
                                {
                                    m_sceneIsDirty = false;
                                    // ensure scene is in ResourceManager's list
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
                    // Pre fill with current scene path if available, otherwise use default
                    if (!m_currentSceneFilePath.empty())
                    {
                        strncpy_s(m_fileDialogBuffer, m_currentSceneFilePath.c_str(), sizeof(m_fileDialogBuffer) - 1);
                        m_fileDialogBuffer[sizeof(m_fileDialogBuffer) - 1] = '\0';
                    }
                    else
                    {
                        // Try to get from LoadedScene
                        auto core = m_core.lock();
                        if (core)
                        {
                            auto scene = core->GetActiveScene();
                            if (scene)
                            {
                                auto loadedScene = std::dynamic_pointer_cast<LoadedScene>(scene);
                                if (loadedScene && !loadedScene->GetSceneFilePath().empty())
                                {
                                    strncpy_s(m_fileDialogBuffer, loadedScene->GetSceneFilePath().c_str(), sizeof(m_fileDialogBuffer) - 1);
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

            // Rendering menu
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

            // Run game buttonn
            ImGui::SameLine(ImGui::GetWindowWidth() - 100);  
            if (ImGui::Button("Run Game"))
            {
                if (m_sceneIsDirty)
                {
                    m_showUnsavedChangesDialog = true;
                    m_pendingRunGameAfterSave = true;  // Set to true so game runs after save prompt
                }
                else
                {
                    m_requestRunGame = true;
                }
                std::cout << "Run Game button clicked, requesting game mode switch" << std::endl;
            }

            ImGui::EndMenuBar();
        }
        
        if (m_showPostProcessingParameters)
        {
            RenderPostProcessingParametersWindow();
        }
        
        if (m_showBackgroundColorEditor)
        {
            RenderBackgroundColorEditor();
        }
        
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

            // postprocessing shader dropdown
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

            if (ImGui::MenuItem("Edit Parameters"))
            {
                m_showPostProcessingParameters = true;
            }

            ImGui::Separator();

            if (ImGui::MenuItem("View postprocessing", nullptr, &m_viewPostProcessing))
            {
                // toggle handled by imGui menu bool pointer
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

        const auto& parameters = postProcessingSystem->GetAllParameters();

        // For bloom shader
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
            ImGui::TextDisabled("Gamma correction (brightness)");
        }
        // For blur shader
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
        // For base postProcessing shader
        else if (selectedShader == "PostProcessing")
        {
            ImGui::TextDisabled("This shader has no parameters.");
        }
        else
        {
            // Todo : other shaders parameter support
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
        ImGui::TextDisabled("This color will be used as scene background.");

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
            shadowResolution = 2048;  // fefault value
        }

        if (ImGui::InputInt("Shadow Map Resolution", &shadowResolution, 256, 512))
        {
            // clamp to resonable sizes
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
        ImGui::TextDisabled("Shadow map will be 1:1 aspect ratio");

        ImGui::End();
    }

    void EditorSystem::RenderHierarchy()
    {
        ImGui::Text("Hierarchy");
        
        // mode switching buttons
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
                    
                    // find all gamobjects witout parents (rootGameObjects)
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
                    
                    // render root gameObjects and their children recursively
                    for (const auto& gameObject : rootGameObjects)
                    {
                        RenderGameObjectHierarchy(gameObject, 0);
                    }

                    // buttons at bottom of hierarchy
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
                                m_selectedGameObject = newGameObject;
                                m_selectedUIObject.reset();
                                MarkSceneDirty();
                            }
                        }
                    }
                    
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
                    
                    if (m_waitingForChildSelection || m_waitingForParentSelection)
                    {
                        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(1.0f, 1.0f, 0.0f, 0.5f));
                        if (ImGui::Button(m_waitingForChildSelection ? "Select Child Object" : "Select Parent Object", ImVec2(-1, 0)))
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
                            // start parnting mode wait for child selection
                            m_waitingForChildSelection = true;
                            m_pendingChildObject.reset();
                        }
                    }
                    
                    // unparent
                    bool canUnparent = m_selectedGameObject && m_selectedGameObject->GetParent();
                    if (!canUnparent) ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * 0.5f);
                    
                    if (ImGui::Button("Unparent", ImVec2(-1, 0)) && canUnparent)
                    {
                        m_selectedGameObject->SetParent(nullptr);
                        MarkSceneDirty();
                    }
                    
                    if (!canUnparent) ImGui::PopStyleVar();
                }
                // UIObjects mode
                else 
                {
                    const auto& uiObjects = scene->GetUIObjects();
                    
                    for (const auto& uiObject : uiObjects)
                    {
                        if (!uiObject || !uiObject->IsAlive())
                        {
                            continue;
                        }

                        // use object pointer to ensure uniqueness
                        ImGui::PushID(static_cast<void*>(uiObject.get()));
                        
                        // use UIObject name
                        std::string label = uiObject->GetName();
                        if (label.empty())
                        {
                            label = "UIObject";
                        }

                        bool isSelected = (m_selectedUIObject.get() == uiObject.get());
                        
                        if (ImGui::Selectable(label.c_str(), isSelected))
                        {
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
                                // name generated in uiObject constructor
                                
                                auto uiSystem = core->GetUISystem();
                                if (uiSystem && uiSystem->IsInitialized())
                                {
                                    uiSystem->AddUIObject(newUIObject);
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
        
        // get alive children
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
        
        // tree node flags
        ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanAvailWidth;
        if (isSelected) flags |= ImGuiTreeNodeFlags_Selected;
        if (!hasChildren) flags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;
        
        bool nodeOpen = ImGui::TreeNodeEx(label.c_str(), flags);
        
        // handle selection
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

        // scene view size
        ImVec2 viewportSize = ImGui::GetContentRegionAvail();
        int viewportWidth = static_cast<int>(viewportSize.x);
        int viewportHeight = static_cast<int>(viewportSize.y);

        m_sceneViewFocused = ImGui::IsWindowFocused();

        // update  aspect ratio if viewport size changed
        if (viewportWidth > 0 && viewportHeight > 0 && 
            (viewportWidth != m_sceneViewWidth || viewportHeight != m_sceneViewHeight))
        {
            m_sceneViewWidth = viewportWidth;
            m_sceneViewHeight = viewportHeight;
            float aspect = static_cast<float>(viewportWidth) / static_cast<float>(viewportHeight);
            m_editorCamera->SetAspectRatio(aspect);
            
            renderSystem->ResizeRenderTexture(viewportWidth, viewportHeight);
            
            // update UI anchors
            auto activeScene = core->GetActiveScene();
            if (activeScene)
            {
                activeScene->UpdateUIAnchors(viewportWidth, viewportHeight);
            }
        }

        // Determine which rendertexture to use, postprocessing or raw
        auto postProcessingSystem = core->GetPostProcessingSystem();
        bool usePostProcessed = m_viewPostProcessing && postProcessingSystem && postProcessingSystem->IsEnabled() && m_postProcessedTexture && m_postProcessedTexture->IsValid();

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

        // Hierarchy render
        // UI Objects
        if (m_hierarchyMode == HierarchyMode::UIObjects)
        {
            if (viewportWidth > 0 && viewportHeight > 0)
            {
                bool needsCreate = !m_uiRenderTexture || !m_uiRenderTexture->IsValid();
                bool needsResize = !needsCreate && (m_uiRenderTexture->GetWidth() != viewportWidth || m_uiRenderTexture->GetHeight() != viewportHeight);
                
                if (needsCreate)
                {
                    m_uiRenderTexture = std::make_shared<RenderTexture>();
                    if (!m_uiRenderTexture->Create(viewportWidth, viewportHeight))
                    {
                        std::cerr << "EditorSystem: Failed to create UI render texture" << std::endl;
                        ImGui::Text("Failed to create UI render texture");
                        return;
                    }
                }
                else if (needsResize)
                {
                    m_uiRenderTexture->Resize(viewportWidth, viewportHeight);
                }
            }
            
            // Render uiObjects to render texture
            auto uiSystem = core->GetUISystem();
            if (uiSystem && uiSystem->IsInitialized() && m_uiRenderTexture && m_uiRenderTexture->IsValid())
            {
                m_uiRenderTexture->Bind();
                glViewport(0, 0, viewportWidth, viewportHeight);
                
                // background
                glClearColor(0.2f, 0.2f, 0.2f, 1.0f);
                glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
                
                // scale factor from game window to view window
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
             
                uiSystem->BeginRender();
                
                uiSystem->Render(viewportWidth, viewportHeight);
                
                uiSystem->EndRender();
                
                m_uiRenderTexture->Unbind();

                if (windowSystem)
                {
                    glViewport(0, 0, windowSystem->GetWidth(), windowSystem->GetHeight());
                }
                
                // display the render texture in editor
                auto colorTexture = m_uiRenderTexture->GetColorTexture();
                if (colorTexture && colorTexture->id() != 0)
                {
                    ImVec2 displaySize = viewportSize;   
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
            // render 3D scene
            if (colorTexture)
            {
                if (colorTexture && textureWidth > 0 && textureHeight > 0)
                {
                    // aspect ratio of render texture
                    float textureAspect = static_cast<float>(textureWidth) / static_cast<float>(textureHeight);
                    
                    float viewportAspect = viewportSize.x / viewportSize.y;
                    ImVec2 displaySize;
                    
                    if (viewportAspect > textureAspect)
                    {
                        // fit tp height
                        displaySize.y = viewportSize.y;
                        displaySize.x = viewportSize.y * textureAspect;
                    }
                    else
                    {
                        // fit to width
                        displaySize.x = viewportSize.x;
                        displaySize.y = viewportSize.x / textureAspect;
                    }
                    
                    // Center image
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
                    
                    // Store cursor position
                    ImVec2 imageStartPos = ImGui::GetCursorPos();
                    
                    // create an invisible button to detect when cursor is on view window, for editor camera movement
                    ImGui::InvisibleButton("SceneViewCameraControl", displaySize);
                    bool imageHovered = ImGui::IsItemHovered();
                    bool rightMouseDownOnImage = ImGui::IsMouseDown(1) && imageHovered;
                    
                    ImGui::SetCursorPos(imageStartPos);
                    ImGui::Image((void*)(intptr_t)colorTexture->id(), displaySize, ImVec2(0, 1), ImVec2(1, 0));
                    
                    bool imageWidgetHovered = ImGui::IsItemHovered();
                    
                    // check if mouse is over view panel
                    m_sceneViewHovered = imageHovered || imageWidgetHovered;
                }
            }
            else
            {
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

        // position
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

        // Scale 
        glm::vec3 scale = transform->GetScale();
        float scaleArr[3] = { scale.x, scale.y, scale.z };
        
        // Clamp scale values to prevent zero or negative values and values too large
        const float minScale = 0.001f; 
        const float maxScale = 1000.0f; 
        
        if (ImGui::DragFloat3("Scale", scaleArr, 0.01f, minScale, maxScale, "%.3f"))
        {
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

        // camera control mode
        int controlMode = static_cast<int>(camera->GetControlMode());
        const char* modeNames[] = { "Rotation", "Look At" };
        if (ImGui::Combo("Control Mode", &controlMode, modeNames, 2))
        {
            camera->SetControlMode(static_cast<CameraComponent::ControlMode>(controlMode));
            MarkSceneDirty();
        }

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

        float fov = camera->GetFOV();
        if (ImGui::DragFloat("FOV", &fov, 1.0f, 30.0f, 120.0f))
        {
            camera->SetFOV(fov);
            MarkSceneDirty();
        }

        float nearPlane = camera->GetNearPlane();
        if (ImGui::DragFloat("Near Plane", &nearPlane, 0.01f, 0.01f, 10.0f))
        {
            camera->SetNearFar(nearPlane, camera->GetFarPlane());
            MarkSceneDirty();
        }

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

        std::string currentShader = render->GetShaderName();
        if (ImGui::BeginCombo("Shader", currentShader.empty() ? "None" : currentShader.c_str()))
        {
            if (ImGui::Selectable("None", currentShader.empty()))
            {
                // set to default when none seleted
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

        glm::vec3 centerOffset = boxCollider->GetCenterOffset();
        float center[3] = { centerOffset.x, centerOffset.y, centerOffset.z };
        if (ImGui::DragFloat3("Center Offset", center, 0.1f))
        {
            boxCollider->SetCenterOffset(glm::vec3(center[0], center[1], center[2]));
            MarkSceneDirty();
        }

        glm::vec3 halfExtents = boxCollider->GetHalfExtents();
        float extents[3] = { halfExtents.x, halfExtents.y, halfExtents.z };
        if (ImGui::DragFloat3("Half Extents", extents, 0.1f, 0.001f, 1000.0f))
        {
            boxCollider->SetHalfExtents(glm::vec3(extents[0], extents[1], extents[2]));
            MarkSceneDirty();
        }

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

        float mass = rigidbody->GetMass();
        if (ImGui::DragFloat("Mass", &mass, 0.1f, 0.001f, 1000.0f))
        {
            rigidbody->SetMass(mass);
            MarkSceneDirty();
        }

        bool useGravity = rigidbody->GetUseGravity();
        if (ImGui::Checkbox("Use Gravity", &useGravity))
        {
            rigidbody->SetUseGravity(useGravity);
            MarkSceneDirty();
        }

        glm::vec3 initialVelocity = rigidbody->GetInitialVelocity();
        float initialVel[3] = { initialVelocity.x, initialVelocity.y, initialVelocity.z };
        if (ImGui::DragFloat3("Initial Velocity", initialVel, 0.1f))
        {
            rigidbody->SetInitialVelocity(glm::vec3(initialVel[0], initialVel[1], initialVel[2]));
            MarkSceneDirty();
        }

        glm::vec3 velocity = rigidbody->GetVelocity();
        ImGui::Text("Velocity: (%.2f, %.2f, %.2f)", velocity.x, velocity.y, velocity.z);

        float restitution = rigidbody->GetRestitution();
        if (ImGui::DragFloat("Restitution", &restitution, 0.01f, 0.0f, 1.0f))
        {
            rigidbody->SetRestitution(restitution);
            MarkSceneDirty();
        }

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

        auto& scriptRegistry = ScriptRegistry::GetInstance();

        // Script dropdown with search 
        std::string currentScript = script->GetScriptTypeName();
        std::string previewText = currentScript.empty() ? "None" : currentScript;
        
        if (ImGui::BeginCombo("Script", previewText.c_str()))
        {
            if (ImGui::Selectable("None", currentScript.empty()))
            {
                script->SetScriptTypeName("");
                MarkSceneDirty();
            }

            auto scriptNames = scriptRegistry.GetAllScriptNames();
            
            // show all available scripts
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
            
            if (scriptNames.empty())
            {
                ImGui::TextDisabled("No scripts available");
            }
            
            ImGui::EndCombo();
        }
        
        // current script status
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

        glm::vec3 color = pointLight->GetColor();
        float colorArray[3] = { color.x, color.y, color.z };
        if (ImGui::ColorEdit3("Color", colorArray))
        {
            pointLight->SetColor(glm::vec3(colorArray[0], colorArray[1], colorArray[2]));
            MarkSceneDirty();
        }

        float diffuseAmount = pointLight->GetDiffuseAmount();
        if (ImGui::SliderFloat("Diffuse Amount", &diffuseAmount, 0.0f, 2.0f))
        {
            pointLight->SetDiffuseAmount(diffuseAmount);
            MarkSceneDirty();
        }

        float specularAmount = pointLight->GetSpecularAmount();
        if (ImGui::SliderFloat("Specular Amount", &specularAmount, 0.0f, 2.0f))
        {
            pointLight->SetSpecularAmount(specularAmount);
            MarkSceneDirty();
        }

        float intensity = pointLight->GetIntensity();
        if (ImGui::SliderFloat("Intensity", &intensity, 0.0f, 10.0f))
        {
            pointLight->SetIntensity(intensity);
            MarkSceneDirty();
        }

        float range = pointLight->GetRange();
        if (ImGui::SliderFloat("Range", &range, 0.1f, 1000.0f))
        {
            pointLight->SetRange(range);
            MarkSceneDirty();
        }
        ImGui::TextDisabled("Distance at which light fades");
    }

    void EditorSystem::RenderAudioSourceInspector(std::shared_ptr<AudioSourceComponent> audioSource)
    {
        if (!audioSource)
        {
            return;
        }

        auto& resourceManager = ResourceManager::GetInstance();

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

        float volume = audioSource->GetVolume();
        if (ImGui::SliderFloat("Volume", &volume, 0.0f, 1.0f))
        {
            audioSource->SetVolume(volume);
            MarkSceneDirty();
        }

        bool loop = audioSource->GetLoop();
        if (ImGui::Checkbox("Loop", &loop))
        {
            audioSource->SetLoop(loop);
            MarkSceneDirty();
        }

        bool playOnStart = audioSource->GetPlayOnStart();
        if (ImGui::Checkbox("Play on Start", &playOnStart))
        {
            audioSource->SetPlayOnStart(playOnStart);
            MarkSceneDirty();
        }

        bool useProximity = audioSource->GetUseProximity();
        if (ImGui::Checkbox("Use Proximity", &useProximity))
        {
            audioSource->SetUseProximity(useProximity);
            MarkSceneDirty();
        }

        // only show if proximity is enabled
        if (useProximity)
        {
            float radius = audioSource->GetRadius();
            if (ImGui::SliderFloat("Radius", &radius, 0.1f, 100.0f))
            {
                audioSource->SetRadius(radius);
                MarkSceneDirty();
            }
            ImGui::TextDisabled("Hearing radius for proximity audio");

            float falloffGradient = audioSource->GetFalloffGradient();
            if (ImGui::SliderFloat("Falloff Gradient", &falloffGradient, 0.0f, 5.0f))
            {
                audioSource->SetFalloffGradient(falloffGradient);
                MarkSceneDirty();
            }
            ImGui::TextDisabled("Volume falloff curve (1.0 = linear, >1.0 = sharp falloff)");
        }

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
        ImGui::TextDisabled("Attach to player GameObject to hear proximity based audio");
    }

    void EditorSystem::RenderInspector()
    {
        if (m_hierarchyMode == HierarchyMode::GameObjects)
        {
            if (m_selectedGameObject)
            {
                // gameobject name editing
                ImGui::Text("Name:");
                char nameBuffer[256];
                strncpy_s(nameBuffer, m_selectedGameObject->GetName().c_str(), sizeof(nameBuffer) - 1);
                nameBuffer[sizeof(nameBuffer) - 1] = '\0';
                if (ImGui::InputText("##GameObjectName", nameBuffer, sizeof(nameBuffer)))
                {
                    std::string newName = std::string(nameBuffer);
                    // prevent empty names
                    if (newName.empty())
                    {
                        newName = "GameObject";
                    }
                    
                    // duplicate names check and make unqiue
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

                // Tag dropdown (Unity-like)
                ImGui::Text("Tag:");
                static const char* s_tagOptions[] = { "Untagged", "Collectable" };
                static const int s_tagCount = sizeof(s_tagOptions) / sizeof(s_tagOptions[0]);
                int tagIndex = 0;
                const std::string& currentTag = m_selectedGameObject->GetTag();
                for (int i = 0; i < s_tagCount; ++i)
                {
                    if (currentTag == s_tagOptions[i])
                    {
                        tagIndex = i;
                        break;
                    }
                }
                if (ImGui::Combo("##GameObjectTag", &tagIndex, s_tagOptions, s_tagCount))
                {
                    m_selectedGameObject->SetTag(s_tagOptions[tagIndex]);
                    MarkSceneDirty();
                }

                ImGui::Separator();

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
        // UIObjects mode
        else 
        {
            if (m_selectedUIObject)
            {
                // uiobjet name editing
                ImGui::Text("Name:");
                char nameBuffer[256];
                strncpy_s(nameBuffer, m_selectedUIObject->GetName().c_str(), sizeof(nameBuffer) - 1);
                nameBuffer[sizeof(nameBuffer) - 1] = '\0';
                if (ImGui::InputText("##UIObjectName", nameBuffer, sizeof(nameBuffer)))
                {
                    std::string newName = std::string(nameBuffer);
                    // prevent empty names
                    if (newName.empty())
                    {
                        newName = "UIObject";
                    }
                    
                    // duplicate names check and make unqiue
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
        auto render = gameObject->GetComponent<RenderComponent>();
        auto camera = gameObject->GetComponent<CameraComponent>();
        auto script = gameObject->GetComponent<ScriptComponent>();
        auto boxCollider = gameObject->GetComponent<BoxColliderComponent>();
        auto rigidbody = gameObject->GetComponent<RigidbodyComponent>();
        auto input = gameObject->GetComponent<InputComponent>();
        auto uniforms = gameObject->GetComponent<ShaderUniformComponent>();
        auto pointLight = gameObject->GetComponent<PointLightComponent>();
        auto audioSource = gameObject->GetComponent<AudioSourceComponent>();
        auto audioListener = gameObject->GetComponent<AudioListenerComponent>();

        // Transform Component allways present
        auto transform = gameObject->GetComponent<TransformComponent>();
        if (transform)
        {
            if (ImGui::CollapsingHeader("Transform", ImGuiTreeNodeFlags_DefaultOpen))
            {
                RenderTransformInspector(transform);
            }
        }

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

        // add Component button
        ImGui::Separator();
        if (ImGui::Button("Add Component", ImVec2(-1, 0)))
        {
            ImGui::OpenPopup("AddComponentPopup");
        }

        if (ImGui::BeginPopup("AddComponentPopup"))
        {
            // available component types list
            std::vector<std::pair<std::string, bool>> componentTypes = {
                {"RenderComponent", render != nullptr},
                {"CameraComponent", camera != nullptr},
                {"ScriptComponent", script != nullptr},
                {"BoxColliderComponent", boxCollider != nullptr},
                {"RigidbodyComponent", rigidbody != nullptr},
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

        // typeid to get component type name
        const char* typeName = typeid(*component).name();
        
        return std::string(typeName);
    }

    void EditorSystem::RenderUITransformInspector(std::shared_ptr<UITransformComponent> transform)
    {
        if (!transform)
        {
            return;
        }

        ImGui::Text("UITransform");

        const char* anchorNames[] = {
            "Top Left", "Top Center", "Top Right",
            "Left Center", "Center", "Right Center",
            "Bottom Left", "Bottom Center", "Bottom Right"
        };
        int currentAnchor = static_cast<int>(transform->GetAnchor());
        if (ImGui::Combo("Anchor", &currentAnchor, anchorNames, 9))
        {
            // Use scene view size not full window size
            int viewportWidth = m_sceneViewWidth > 0 ? m_sceneViewWidth : 1280;
            int viewportHeight = m_sceneViewHeight > 0 ? m_sceneViewHeight : 720;
            
            transform->SetAnchor(static_cast<UITransformComponent::Anchor>(currentAnchor), viewportWidth, viewportHeight );
            MarkSceneDirty();
        }

        glm::vec2 position = transform->GetPosition();
        float pos[2] = { position.x, position.y };
        if (ImGui::DragFloat2("Position", pos, 1.0f))
        {
            transform->SetPosition(glm::vec2(pos[0], pos[1]));
            int viewportWidth = m_sceneViewWidth > 0 ? m_sceneViewWidth : 1280;
            int viewportHeight = m_sceneViewHeight > 0 ? m_sceneViewHeight : 720;
            transform->RecalculateAnchorOffset(viewportWidth, viewportHeight);
            MarkSceneDirty();
        }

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

        std::string text = button->GetText();
        char textBuffer[256];
        strncpy_s(textBuffer, text.c_str(), sizeof(textBuffer) - 1);
        textBuffer[sizeof(textBuffer) - 1] = '\0';
        if (ImGui::InputText("Text", textBuffer, sizeof(textBuffer)))
        {
            button->SetText(std::string(textBuffer));
            MarkSceneDirty();
        }

        auto& resourceManager = ResourceManager::GetInstance();
        std::string currentFontPath = button->GetFontPath();
        std::string previewText = currentFontPath.empty() ? "Default" : currentFontPath;
        
        if (ImGui::BeginCombo("Font", previewText.c_str()))
        {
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
            
            auto fontFiles = resourceManager.GetAvailableFontFiles();
            
            // Show all available fonts
            for (const auto& fontPath : fontFiles)
            {
                bool isSelected = (fontPath == currentFontPath);
                if (ImGui::Selectable(fontPath.c_str(), isSelected))
                {
                    button->SetFontPath(fontPath);
                    MarkSceneDirty();
                    
                    // clean up unused fonts after font change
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
            
            if (fontFiles.empty())
            {
                ImGui::TextDisabled("No fonts available");
            }
            
            ImGui::EndCombo();
        }

        unsigned int fontSize = button->GetFontSize();
        int fontSizeInt = static_cast<int>(fontSize);
        if (ImGui::DragInt("Font Size", &fontSizeInt, 1.0f, 0, 200, "%d", ImGuiSliderFlags_AlwaysClamp))
        {
            if (fontSizeInt >= 0)
            {
                button->SetFontSize(static_cast<unsigned int>(fontSizeInt));
                MarkSceneDirty();
                
                // clean up unused fonts after font size change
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

        ImGui::Separator();
        ImGui::Text("Text Color:");
        glm::vec4 textColor = button->GetTextColor();
        float textColorArray[4] = { textColor.r, textColor.g, textColor.b, textColor.a };
        if (ImGui::ColorEdit4("Text Color", textColorArray, ImGuiColorEditFlags_AlphaBar | ImGuiColorEditFlags_AlphaPreview))
        {
            button->SetTextColor(glm::vec4(textColorArray[0], textColorArray[1], textColorArray[2], textColorArray[3]));
            MarkSceneDirty();
        }

        ImGui::Separator();
        ImGui::Text("Script:");
        auto& scriptRegistry = ScriptRegistry::GetInstance();
        std::string currentScript = button->GetScriptTypeName();
        previewText = currentScript.empty() ? "None" : currentScript;
        
        if (ImGui::BeginCombo("Button Script", previewText.c_str()))
        {
            if (ImGui::Selectable("None", currentScript.empty()))
            {
                button->SetScriptTypeName("");
                MarkSceneDirty();
            }
            
            auto scriptNames = scriptRegistry.GetAllScriptNames();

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

        std::string textContent = text->GetText();
        char textBuffer[256];
        strncpy_s(textBuffer, textContent.c_str(), sizeof(textBuffer) - 1);
        textBuffer[sizeof(textBuffer) - 1] = '\0';
        if (ImGui::InputText("Text", textBuffer, sizeof(textBuffer)))
        {
            text->SetText(std::string(textBuffer));
            MarkSceneDirty();
        }

        auto& resourceManager = ResourceManager::GetInstance();
        std::string currentFontPath = text->GetFontPath();
        std::string previewText = currentFontPath.empty() ? "Default" : currentFontPath;
        
        if (ImGui::BeginCombo("Font", previewText.c_str()))
        {
            if (ImGui::Selectable("Default", currentFontPath.empty()))
            {
                text->SetFontPath("");
                MarkSceneDirty();
                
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
            
            auto fontFiles = resourceManager.GetAvailableFontFiles();
            for (const auto& fontPath : fontFiles)
            {
                bool isSelected = (fontPath == currentFontPath);
                if (ImGui::Selectable(fontPath.c_str(), isSelected))
                {
                    text->SetFontPath(fontPath);
                    MarkSceneDirty();
                    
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
            
            if (fontFiles.empty())
            {
                ImGui::TextDisabled("No fonts available");
            }
            
            ImGui::EndCombo();
        }

        unsigned int fontSize = text->GetFontSize();
        int fontSizeInt = static_cast<int>(fontSize);
        if (ImGui::DragInt("Font Size", &fontSizeInt, 1.0f, 0, 200, "%d", ImGuiSliderFlags_AlwaysClamp))
        {
            if (fontSizeInt >= 0)
            {
                text->SetFontSize(static_cast<unsigned int>(fontSizeInt));
                MarkSceneDirty();
                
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

        // UITransform Component allways present
        auto transform = uiObject->GetComponent<UITransformComponent>();
        if (transform)
        {
            if (ImGui::CollapsingHeader("UITransform", ImGuiTreeNodeFlags_DefaultOpen))
            {
                RenderUITransformInspector(transform);
            }
        }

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

        ImGui::Separator();
        if (ImGui::Button("Add Component", ImVec2(-1, 0)))
        {
            ImGui::OpenPopup("AddUIComponentPopup");
        }

        if (ImGui::BeginPopup("AddUIComponentPopup"))
        {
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
            
            // set initiaal position to 0,0 with BottomLeft anchor for new buttons
            auto transform = uiObject->GetComponent<UITransformComponent>();
            if (transform)
            {
                auto core = m_core.lock();
                if (core)
                {
                    int viewportWidth = m_sceneViewWidth > 0 ? m_sceneViewWidth : 1280;
                    int viewportHeight = m_sceneViewHeight > 0 ? m_sceneViewHeight : 720;
                    
                    
                    if (viewportWidth > 0 && viewportHeight > 0)
                    {
                        transform->SetPosition(glm::vec2(0.0f, 0.0f));
                        transform->SetAnchor(UITransformComponent::Anchor::BottomLeft, viewportWidth, viewportHeight);
                    }
                }
            }
            
            auto core = m_core.lock();
            if (core)
            {
                auto uiSystem = core->GetUISystem();
                if (uiSystem && uiSystem->IsInitialized())
                {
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
                    
                    if (!alreadyAdded)
                    {
                        uiSystem->AddUIObject(uiObject);
                        uiObject->Start();
                    }
                }
            }
        }
        else if (componentType == "UITextComponent")
        {
            uiObject->AddComponent<UITextComponent>();
            
            // set initiaal position to 0,0 with BottomLeft anchor for new text
            auto transform = uiObject->GetComponent<UITransformComponent>();
            if (transform)
            {
                auto core = m_core.lock();
                if (core)
                {
                    int viewportWidth = m_sceneViewWidth > 0 ? m_sceneViewWidth : 1280;
                    int viewportHeight = m_sceneViewHeight > 0 ? m_sceneViewHeight : 720;
                 
                    
                    if (viewportWidth > 0 && viewportHeight > 0)
                    {
                        transform->SetPosition(glm::vec2(0.0f, 0.0f));
                        transform->SetAnchor(UITransformComponent::Anchor::BottomLeft, viewportWidth, viewportHeight);
                    }
                }
            }
            
            auto core = m_core.lock();
            if (core)
            {
                auto uiSystem = core->GetUISystem();
                if (uiSystem && uiSystem->IsInitialized())
                {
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
                    
                    if (!alreadyAdded)
                    {
                        uiSystem->AddUIObject(uiObject);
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
        
        // Check if base name is already unique 
        bool isUnique = true;
        for (const auto& gameObject : gameObjects)
        {
            if (gameObject && gameObject->IsAlive() && gameObject.get() != excludeObject.get() && gameObject->GetName() == candidateName)
            {
                isUnique = false;
                break;
            }
        }
        
        if (isUnique)
        {
            return candidateName;
        }
        
        // find first available name by appenmding suffix
        while (true)
        {
            suffix++;
            candidateName = baseName + "_" + std::to_string(suffix);
            
            bool nameExists = false;
            for (const auto& gameObject : gameObjects)
            {
                if (gameObject && gameObject->IsAlive() && gameObject.get() != excludeObject.get() && gameObject->GetName() == candidateName)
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
        
        // Check if base name is already unique 
        bool isUnique = true;
        for (const auto& uiObject : uiObjects)
        {
            if (uiObject && uiObject->IsAlive() && uiObject.get() != excludeObject.get() && uiObject->GetName() == candidateName)
            {
                isUnique = false;
                break;
            }
        }
        
        if (isUnique)
        {
            return candidateName;
        }
        
        // find first available name by appenmding suffix
        while (true)
        {
            suffix++;
            candidateName = baseName + "_" + std::to_string(suffix);
            
            bool nameExists = false;
            for (const auto& uiObject : uiObjects)
            {
                if (uiObject && uiObject->IsAlive() && uiObject.get() != excludeObject.get() && uiObject->GetName() == candidateName)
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
        duplicated->SetTag(source->GetTag());

        if (newParent)
        {
            duplicated->SetParent(newParent);
        }

        // copy all components (if present) over to duplicate object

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

        if (auto srcScript = source->GetComponent<ScriptComponent>())
        {
            auto dstScript = duplicated->AddComponent<ScriptComponent>();
            if (!srcScript->GetScriptTypeName().empty())
            {
                dstScript->SetScriptTypeName(srcScript->GetScriptTypeName());
            }
        }

        if (auto srcCollider = source->GetComponent<BoxColliderComponent>())
        {
            auto dstCollider = duplicated->AddComponent<BoxColliderComponent>(
                srcCollider->GetCenterOffset(), srcCollider->GetHalfExtents()
            );
            dstCollider->SetIsTrigger(srcCollider->IsTrigger());
        }

        if (auto srcRigidbody = source->GetComponent<RigidbodyComponent>())
        {
            auto dstRigidbody = duplicated->AddComponent<RigidbodyComponent>(
                srcRigidbody->GetMass(), srcRigidbody->GetUseGravity()
            );
            dstRigidbody->SetInitialVelocity(srcRigidbody->GetInitialVelocity());
            dstRigidbody->SetRestitution(srcRigidbody->GetRestitution());
            dstRigidbody->SetFriction(srcRigidbody->GetFriction());
        }

        if (auto srcUniforms = source->GetComponent<ShaderUniformComponent>())
        {
            auto dstUniforms = duplicated->AddComponent<ShaderUniformComponent>();
            dstUniforms->SetShaderName(srcUniforms->GetShaderName());
        }

        if (auto srcPointLight = source->GetComponent<PointLightComponent>())
        {
            auto dstPointLight = duplicated->AddComponent<PointLightComponent>();
            dstPointLight->SetColor(srcPointLight->GetColor());
            dstPointLight->SetDiffuseAmount(srcPointLight->GetDiffuseAmount());
            dstPointLight->SetSpecularAmount(srcPointLight->GetSpecularAmount());
            dstPointLight->SetIntensity(srcPointLight->GetIntensity());
            dstPointLight->SetRange(srcPointLight->GetRange());
        }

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
