#pragma once

#include "Core.h"
#include "EditorCamera.h"
#include "GameObject.h"
#include "UIObject.h"
#include "TransformComponent.h"
#include "UITransformComponent.h"
#include "UIButtonComponent.h"
#include "UITextComponent.h"
#include "CameraComponent.h"
#include "RenderComponent.h"
#include "ScriptComponent.h"
#include "RigidbodyComponent.h"
#include "BoxColliderComponent.h"
#include "PointLightComponent.h"
#include "AudioSourceComponent.h"
#include "AudioListenerComponent.h"
#include "Scene.h"
#include "RenderTexture.h"
#include <imgui.h>
#include <memory>
#include <string>

// Forward declare ImGui types
struct ImGuiContext;
struct ImGuiIO;

namespace ENGINE
{
    /**
     * @brief Editor system managing ImGui-based editor interface
     * Handles hierarchy, scene view, inspector, and mode switching
     */
    class EditorSystem
    {
    public:
        enum class HierarchyMode
        {
            GameObjects,
            UIObjects
        };

        EditorSystem(CoreWeakPtr core);
        ~EditorSystem();

        bool Initialize();
        void Shutdown();

        void Update(float deltaTime);
        void Render();

        // Editor state
        bool IsEditorMode() const { return m_editorMode; }
        void SetEditorMode(bool enabled) { m_editorMode = enabled; }
        bool RequestRunGame() const { return m_requestRunGame; }
        void ClearRunGameRequest() { m_requestRunGame = false; }

        // Selection
        GameObjectPtr GetSelectedGameObject() const { return m_selectedGameObject; }
        void SetSelectedGameObject(GameObjectPtr gameObject) { m_selectedGameObject = gameObject; }
        UIObjectPtr GetSelectedUIObject() const { return m_selectedUIObject; }
        void SetSelectedUIObject(UIObjectPtr uiObject) { m_selectedUIObject = uiObject; }

        // Scene file path access
        std::string GetCurrentSceneFilePath() const { return m_currentSceneFilePath; }
        void SetCurrentSceneFilePath(const std::string& filepath) { m_currentSceneFilePath = filepath; }

        // Editor camera access
        std::shared_ptr<EditorCamera> GetEditorCamera() { return m_editorCamera; }

        // Force scene view to resize on next frame (useful after context switch)
        void ResetSceneViewSize() { m_sceneViewWidth = 0; m_sceneViewHeight = 0; }

        // Post-processing preview
        bool IsViewPostProcessingEnabled() const { return m_viewPostProcessing; }
        std::shared_ptr<RenderTexture> GetPostProcessedTexture() { return m_postProcessedTexture; }
        void SetPostProcessedTexture(std::shared_ptr<RenderTexture> texture) { m_postProcessedTexture = texture; }
        void GetSceneViewSize(int& width, int& height) const { width = m_sceneViewWidth; height = m_sceneViewHeight; }

    private:
        void RenderMenuBar();
        void RenderPostProcessingMenu();
        void RenderPostProcessingParametersWindow();
        void RenderBackgroundColorEditor();
        void RenderShadowSettingsWindow();
        void RenderHierarchy();
        void RenderGameObjectHierarchy(GameObjectPtr gameObject, int depth = 0);
        void RenderSceneView();
        void RenderInspector();

        void RenderTransformInspector(std::shared_ptr<TransformComponent> transform);
        void RenderCameraInspector(std::shared_ptr<CameraComponent> camera);
        void RenderRenderInspector(std::shared_ptr<RenderComponent> render);
        void RenderBoxColliderInspector(std::shared_ptr<BoxColliderComponent> boxCollider);
        void RenderRigidbodyInspector(std::shared_ptr<RigidbodyComponent> rigidbody);
        void RenderScriptInspector(std::shared_ptr<ScriptComponent> script);
        void RenderPointLightInspector(std::shared_ptr<PointLightComponent> pointLight);
        void RenderAudioSourceInspector(std::shared_ptr<AudioSourceComponent> audioSource);
        void RenderAudioListenerInspector(std::shared_ptr<AudioListenerComponent> audioListener);
        void RenderUITransformInspector(std::shared_ptr<UITransformComponent> transform);
        void RenderUIButtonInspector(std::shared_ptr<UIButtonComponent> button);
        void RenderUITextInspector(std::shared_ptr<UITextComponent> text);
        void RenderComponentList(GameObjectPtr gameObject);
        void RenderUIComponentList(UIObjectPtr uiObject);

        std::string GetComponentTypeName(ComponentPtr component) const;
        
        // Component management
        void AddComponentToGameObject(GameObjectPtr gameObject, const std::string& componentType);
        void RemoveComponentFromGameObject(GameObjectPtr gameObject, const std::string& componentType);
        void AddComponentToUIObject(UIObjectPtr uiObject, const std::string& componentType);
        void RemoveComponentFromUIObject(UIObjectPtr uiObject, const std::string& componentType);
        
        // Mark scene as dirty
        void MarkSceneDirty();
        
        // Helper functions for unique name generation
        std::string MakeUniqueGameObjectName(ScenePtr scene, GameObjectPtr excludeObject, const std::string& baseName) const;
        std::string MakeUniqueUIObjectName(ScenePtr scene, UIObjectPtr excludeObject, const std::string& baseName) const;
        
        // GameObject duplication
        GameObjectPtr DuplicateGameObject(GameObjectPtr source);
        GameObjectPtr DuplicateGameObjectRecursive(ScenePtr scene, GameObjectPtr source, GameObjectPtr newParent);

        // Helper for hierarchy selection handling
        void HandleGameObjectSelection(GameObjectPtr gameObject);

        CoreWeakPtr m_core;
        std::shared_ptr<EditorCamera> m_editorCamera;

        bool m_editorMode = true;
        bool m_requestRunGame = false;
        bool m_initialized = false;  // Track if ImGui was initialized

        HierarchyMode m_hierarchyMode = HierarchyMode::GameObjects;
        GameObjectPtr m_selectedGameObject;
        UIObjectPtr m_selectedUIObject;

        // Scene view rendering
        unsigned int m_sceneViewTexture = 0;
        int m_sceneViewWidth = 0;
        int m_sceneViewHeight = 0;
        bool m_sceneViewFocused = false;
        bool m_sceneViewHovered = false;
        bool m_wasSceneViewHovered = false;  // Track previous frame's hover state
        
        // Scene view bounds (for hover detection in Update)
        ImVec2 m_sceneViewImagePos = ImVec2(0, 0);
        ImVec2 m_sceneViewImageSize = ImVec2(0, 0);

        // Input state for editor camera
        bool m_rightMouseDown = false;
        bool m_wasRightMouseDown = false;  // Track previous frame to detect button release
        bool m_justStartedRightClick = false;  // Track if right-click just started this frame
        bool m_justLockedMouse = false;  // Track if mouse was just locked this frame
        bool m_cameraControlActive = false;  // Track if camera control session is active (stays true until right mouse released)
        int m_framesSinceMouseLock = 0;  // Count frames since mouse was locked (ignore first 1-2 frames)
        float m_mouseDeltaX = 0.0f;
        float m_mouseDeltaY = 0.0f;

        // Post-processing preview
        bool m_viewPostProcessing = false;  // Whether to show post-processing in editor view
        std::shared_ptr<RenderTexture> m_postProcessedTexture;  // Render texture for post-processed scene
        
        // Post-processing UI state
        bool m_showPostProcessingParameters = false;  // Whether to show parameter editing window
        
        // Background color editor
        bool m_showBackgroundColorEditor = false;  // Whether to show background color editing window
        
        // Shadow settings
        bool m_showShadowSettings = false;  // Whether to show shadow settings window
        
        // UIObjects rendering
        std::shared_ptr<RenderTexture> m_uiRenderTexture;  // Render texture for UIObjects in editor view

        // Scene file management
        std::string m_currentSceneFilePath;  // Path to currently loaded scene file
        bool m_showOpenSceneDialog = false;
        bool m_showSaveSceneDialog = false;
        bool m_showSaveSceneAsDialog = false;
        char m_fileDialogBuffer[512];
        
        // Scene dirty flag tracking
        bool m_sceneIsDirty = false;
        
        // Unsaved changes dialog
        bool m_showUnsavedChangesDialog = false;
        bool m_pendingRunGameAfterSave = false;
        bool m_pendingNewScene = false;  // Track if we want to create new scene after save
        bool m_pendingOpenScene = false;  // Track if we want to open scene after save
        
        // Error message display
        std::string m_errorMessage;
        bool m_showErrorDialog = false;
        
        // Parenting state
        bool m_waitingForChildSelection = false;  // Waiting for child GameObject selection
        bool m_waitingForParentSelection = false; // Waiting for parent GameObject selection
        GameObjectPtr m_pendingChildObject;        // Child GameObject waiting to be parented
    };
}
