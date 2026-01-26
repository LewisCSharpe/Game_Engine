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

        /**
         * @brief Initialize editor system
         */
        bool Initialize();
        /**
         * @brief Shutdown editor system
         */
        void Shutdown();

        /**
         * @brief Update editor system
         */
        void Update(float deltaTime);
        /**
         * @brief Render editor UI
         */
        void Render();

        /**
         * @brief Check if in editor mode
         */
        bool IsEditorMode() const { return m_editorMode; }
        /**
         * @brief Set editor mode
         */
        void SetEditorMode(bool enabled) { m_editorMode = enabled; }
        /**
         * @brief Check if run game requested
         */
        bool RequestRunGame() const { return m_requestRunGame; }
        /**
         * @brief Clear run game request
         */
        void ClearRunGameRequest() { m_requestRunGame = false; }

        /**
         * @brief Get selected GameObject
         */
        GameObjectPtr GetSelectedGameObject() const { return m_selectedGameObject; }
        /**
         * @brief Set selected GameObject
         */
        void SetSelectedGameObject(GameObjectPtr gameObject) { m_selectedGameObject = gameObject; }
        /**
         * @brief Get selected UIObject
         */
        UIObjectPtr GetSelectedUIObject() const { return m_selectedUIObject; }
        /**
         * @brief Set selected UIObject
         */
        void SetSelectedUIObject(UIObjectPtr uiObject) { m_selectedUIObject = uiObject; }

        /**
         * @brief Get current scene file path
         */
        std::string GetCurrentSceneFilePath() const { return m_currentSceneFilePath; }
        /**
         * @brief Set current scene file path
         */
        void SetCurrentSceneFilePath(const std::string& filepath) { m_currentSceneFilePath = filepath; }

        /**
         * @brief Get editor camera
         */
        std::shared_ptr<EditorCamera> GetEditorCamera() { return m_editorCamera; }

        /**
         * @brief Reset scene view size
         */
        void ResetSceneViewSize() { m_sceneViewWidth = 0; m_sceneViewHeight = 0; }

        /**
         * @brief Check if post-processing preview enabled
         */
        bool IsViewPostProcessingEnabled() const { return m_viewPostProcessing; }
        /**
         * @brief Get post-processed texture
         */
        std::shared_ptr<RenderTexture> GetPostProcessedTexture() { return m_postProcessedTexture; }
        /**
         * @brief Set post-processed texture
         */
        void SetPostProcessedTexture(std::shared_ptr<RenderTexture> texture) { m_postProcessedTexture = texture; }
        /**
         * @brief Get scene view size
         */
        void GetSceneViewSize(int& width, int& height) const { width = m_sceneViewWidth; height = m_sceneViewHeight; }

    private:
        /**
         * @brief Render menu bar
         */
        void RenderMenuBar();
        /**
         * @brief Render post-processing menu
         */
        void RenderPostProcessingMenu();
        /**
         * @brief Render post-processing parameters window
         */
        void RenderPostProcessingParametersWindow();
        /**
         * @brief Render background color editor
         */
        void RenderBackgroundColorEditor();
        /**
         * @brief Render shadow settings window
         */
        void RenderShadowSettingsWindow();
        /**
         * @brief Render hierarchy panel
         */
        void RenderHierarchy();
        /**
         * @brief Render GameObject hierarchy recursively
         */
        void RenderGameObjectHierarchy(GameObjectPtr gameObject, int depth = 0);
        /**
         * @brief Render scene view
         */
        void RenderSceneView();
        /**
         * @brief Render inspector panel
         */
        void RenderInspector();

        /**
         * @brief Render transform component inspector
         */
        void RenderTransformInspector(std::shared_ptr<TransformComponent> transform);
        /**
         * @brief Render camera component inspector
         */
        void RenderCameraInspector(std::shared_ptr<CameraComponent> camera);
        /**
         * @brief Render render component inspector
         */
        void RenderRenderInspector(std::shared_ptr<RenderComponent> render);
        /**
         * @brief Render box collider component inspector
         */
        void RenderBoxColliderInspector(std::shared_ptr<BoxColliderComponent> boxCollider);
        /**
         * @brief Render rigidbody component inspector
         */
        void RenderRigidbodyInspector(std::shared_ptr<RigidbodyComponent> rigidbody);
        /**
         * @brief Render script component inspector
         */
        void RenderScriptInspector(std::shared_ptr<ScriptComponent> script);
        /**
         * @brief Render point light component inspector
         */
        void RenderPointLightInspector(std::shared_ptr<PointLightComponent> pointLight);
        /**
         * @brief Render audio source component inspector
         */
        void RenderAudioSourceInspector(std::shared_ptr<AudioSourceComponent> audioSource);
        /**
         * @brief Render audio listener component inspector
         */
        void RenderAudioListenerInspector(std::shared_ptr<AudioListenerComponent> audioListener);
        /**
         * @brief Render UI transform component inspector
         */
        void RenderUITransformInspector(std::shared_ptr<UITransformComponent> transform);
        /**
         * @brief Render UI button component inspector
         */
        void RenderUIButtonInspector(std::shared_ptr<UIButtonComponent> button);
        /**
         * @brief Render UI text component inspector
         */
        void RenderUITextInspector(std::shared_ptr<UITextComponent> text);
        /**
         * @brief Render component list for GameObject
         */
        void RenderComponentList(GameObjectPtr gameObject);
        /**
         * @brief Render component list for UIObject
         */
        void RenderUIComponentList(UIObjectPtr uiObject);

        /**
         * @brief Get component type name
         */
        std::string GetComponentTypeName(ComponentPtr component) const;
        
        /**
         * @brief Add component to GameObject
         */
        void AddComponentToGameObject(GameObjectPtr gameObject, const std::string& componentType);
        /**
         * @brief Remove component from GameObject
         */
        void RemoveComponentFromGameObject(GameObjectPtr gameObject, const std::string& componentType);
        /**
         * @brief Add component to UIObject
         */
        void AddComponentToUIObject(UIObjectPtr uiObject, const std::string& componentType);
        /**
         * @brief Remove component from UIObject
         */
        void RemoveComponentFromUIObject(UIObjectPtr uiObject, const std::string& componentType);
        
        /**
         * @brief Mark scene as dirty
         */
        void MarkSceneDirty();
        
        /**
         * @brief Make unique GameObject name
         */
        std::string MakeUniqueGameObjectName(ScenePtr scene, GameObjectPtr excludeObject, const std::string& baseName) const;
        /**
         * @brief Make unique UIObject name
         */
        std::string MakeUniqueUIObjectName(ScenePtr scene, UIObjectPtr excludeObject, const std::string& baseName) const;
        
        /**
         * @brief Duplicate GameObject
         */
        GameObjectPtr DuplicateGameObject(GameObjectPtr source);
        /**
         * @brief Duplicate GameObject recursively
         */
        GameObjectPtr DuplicateGameObjectRecursive(ScenePtr scene, GameObjectPtr source, GameObjectPtr newParent);

        /**
         * @brief Handle GameObject selection
         */
        void HandleGameObjectSelection(GameObjectPtr gameObject);

        CoreWeakPtr m_core;
        std::shared_ptr<EditorCamera> m_editorCamera;

        bool m_editorMode = true;
        bool m_requestRunGame = false;
        bool m_initialized = false;  

        HierarchyMode m_hierarchyMode = HierarchyMode::GameObjects;
        GameObjectPtr m_selectedGameObject;
        UIObjectPtr m_selectedUIObject;

        unsigned int m_sceneViewTexture = 0;
        int m_sceneViewWidth = 0;
        int m_sceneViewHeight = 0;
        bool m_sceneViewFocused = false;
        bool m_sceneViewHovered = false;
        bool m_wasSceneViewHovered = false;  
        
        ImVec2 m_sceneViewImagePos = ImVec2(0, 0);
        ImVec2 m_sceneViewImageSize = ImVec2(0, 0);

        bool m_rightMouseDown = false;
        bool m_wasRightMouseDown = false;  
        bool m_justStartedRightClick = false;  
        bool m_justLockedMouse = false;  
        bool m_cameraControlActive = false;  
        int m_framesSinceMouseLock = 0;  
        float m_mouseDeltaX = 0.0f;
        float m_mouseDeltaY = 0.0f;

        bool m_viewPostProcessing = false; 
        std::shared_ptr<RenderTexture> m_postProcessedTexture;  // Render texture for post-processed scene

        bool m_showPostProcessingParameters = false;  
        bool m_showBackgroundColorEditor = false;
        bool m_showShadowSettings = false;  

        std::shared_ptr<RenderTexture> m_uiRenderTexture;  // Render texture for UIObjects in editor view

        std::string m_currentSceneFilePath;  
        bool m_showOpenSceneDialog = false;
        bool m_showSaveSceneDialog = false;
        bool m_showSaveSceneAsDialog = false;
        char m_fileDialogBuffer[512];
        
        bool m_sceneIsDirty = false;
        
        bool m_showUnsavedChangesDialog = false;
        bool m_pendingRunGameAfterSave = false;
        bool m_pendingNewScene = false; 
        bool m_pendingOpenScene = false; 
        
        std::string m_errorMessage;
        bool m_showErrorDialog = false;
        
        bool m_waitingForChildSelection = false;  
        bool m_waitingForParentSelection = false; 
        GameObjectPtr m_pendingChildObject; // Child GameObject waiting to be parented
    };
}
