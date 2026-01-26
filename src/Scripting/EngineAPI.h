#pragma once

/**
 * @file EngineAPI.h
 * @brief Unity-like Engine API for scripts
 * 
 * This provides a clean interface for scripts to access engine functionality
 * without requiring direct linking to engine symbols. Similar to Unity's scripting API.
 * 
 * Usage in scripts:
 *   ENGINE::API::RequestReturnToEditor();
 *   ENGINE::API::SetPaused(true);
 *   bool paused = ENGINE::API::IsPaused();
 *   ENGINE::API::SetButtonText(buttonComponent, "New Text");
 * 
 * Note: Function pointers are registered at runtime when scripts are loaded.
 * This avoids linking issues between the scripts DLL and the main executable.
 */

#include <string>
#include <memory>
#include <glm/glm.hpp>

namespace ENGINE
{
    // Forward declarations
    class Core;
    class UIObject;
    class UIButtonComponent;
    class UITextComponent;
    class AudioSourceComponent;
    class InputManager;
    class TransformComponent;

    /**
     * @brief Unity-like Engine API namespace
     * Provides static methods for accessing engine functionality from scripts
     */
    namespace API
    {
        // Function pointer types
        using RequestReturnToEditorFunc = void(*)();
        using SetPausedFunc = void(*)(bool);
        using IsPausedFunc = bool(*)();
        using GetDeltaTimeFunc = float(*)();
        using GetCurrentTimeFunc = float(*)();
        using IsEditorModeFunc = bool(*)();
        using IsRunningFunc = bool(*)();
        using SetButtonTextFunc = void(*)(std::shared_ptr<UIButtonComponent>, const std::string&);
        using SetTextComponentTextFunc = void(*)(std::shared_ptr<UITextComponent>, const std::string&);
        using PlayAudioFunc = void(*)(std::shared_ptr<AudioSourceComponent>);
        using StopAudioFunc = void(*)(std::shared_ptr<AudioSourceComponent>);
        using GetInputManagerFunc = std::shared_ptr<InputManager>(*)();
        using ShowCursorFunc = void(*)(bool);
        using InputGetKeyDownFunc = bool(*)(std::shared_ptr<InputManager>, const std::string&);
        using InputSetMouseLockFunc = void(*)(std::shared_ptr<InputManager>, bool);
        using InputGetMouseMoveFunc = bool(*)(std::shared_ptr<InputManager>);
        using InputGetMouseXYFunc = void(*)(std::shared_ptr<InputManager>, int&, int&);
        using TransformGetForwardFunc = glm::vec3(*)(std::shared_ptr<TransformComponent>);
        using TransformGetRightFunc = glm::vec3(*)(std::shared_ptr<TransformComponent>);
        using GetUIObjectByNameFunc = std::shared_ptr<UIObject>(*)(const std::string&);

        // Function pointer storage structure
        // This is passed to scripts DLL at runtime to avoid linking issues
        struct EngineAPIFunctions
        {
            RequestReturnToEditorFunc requestReturnToEditor = nullptr;
            SetPausedFunc setPaused = nullptr;
            IsPausedFunc isPaused = nullptr;
            GetDeltaTimeFunc getDeltaTime = nullptr;
            GetCurrentTimeFunc getCurrentTime = nullptr;
            IsEditorModeFunc isEditorMode = nullptr;
            IsRunningFunc isRunning = nullptr;
            SetButtonTextFunc setButtonText = nullptr;
            SetTextComponentTextFunc setTextComponentText = nullptr;
            PlayAudioFunc playAudio = nullptr;
            StopAudioFunc stopAudio = nullptr;
            GetInputManagerFunc getInputManager = nullptr;
            ShowCursorFunc showCursor = nullptr;
            InputGetKeyDownFunc inputGetKeyDown = nullptr;
            InputSetMouseLockFunc inputSetMouseLock = nullptr;
            InputGetMouseMoveFunc inputGetMouseMove = nullptr;
            InputGetMouseXYFunc inputGetMouseXY = nullptr;
            TransformGetForwardFunc transformGetForward = nullptr;
            TransformGetRightFunc transformGetRight = nullptr;
            GetUIObjectByNameFunc getUIObjectByName = nullptr;
        };

        // Global function pointer storage (one instance per module, set at runtime)
        // Using inline static to avoid linking issues - each module gets its own instance
        // The engine sets the function pointers in the scripts DLL via RegisterEngineAPI
        inline EngineAPIFunctions& GetEngineAPIFunctions()
        {
            static EngineAPIFunctions s_engineAPIFunctions;
            return s_engineAPIFunctions;
        }

        // ============================================
        // Core Engine Functionality
        // ============================================
        
        /**
         * @brief Request to return to editor mode from game mode
         */
        inline void RequestReturnToEditor()
        {
            auto& funcs = GetEngineAPIFunctions();
            if (funcs.requestReturnToEditor)
            {
                funcs.requestReturnToEditor();
            }
        }
        
        /**
         * @brief Set the game pause state
         */
        inline void SetPaused(bool paused)
        {
            auto& funcs = GetEngineAPIFunctions();
            if (funcs.setPaused)
            {
                funcs.setPaused(paused);
            }
        }
        
        /**
         * @brief Get the current pause state
         */
        inline bool IsPaused()
        {
            auto& funcs = GetEngineAPIFunctions();
            if (funcs.isPaused)
            {
                return funcs.isPaused();
            }
            return false;
        }
        
        /**
         * @brief Get delta time (time since last frame)
         */
        inline float GetDeltaTime()
        {
            auto& funcs = GetEngineAPIFunctions();
            if (funcs.getDeltaTime)
            {
                return funcs.getDeltaTime();
            }
            return 0.0f;
        }
        
        /**
         * @brief Get current game time
         */
        inline float GetCurrentTime()
        {
            auto& funcs = GetEngineAPIFunctions();
            if (funcs.getCurrentTime)
            {
                return funcs.getCurrentTime();
            }
            return 0.0f;
        }
        
        /**
         * @brief Check if engine is in editor mode
         */
        inline bool IsEditorMode()
        {
            auto& funcs = GetEngineAPIFunctions();
            if (funcs.isEditorMode)
            {
                return funcs.isEditorMode();
            }
            return true;  // Default to editor mode
        }
        
        /**
         * @brief Check if engine is running
         */
        inline bool IsRunning()
        {
            auto& funcs = GetEngineAPIFunctions();
            if (funcs.isRunning)
            {
                return funcs.isRunning();
            }
            return false;
        }
        
        // ============================================
        // UI Functionality
        // ============================================
        
        /**
         * @brief Set button text (convenience method)
         * @param buttonComponent The UIButtonComponent to set text on
         * @param text The text to set
         */
        inline void SetButtonText(std::shared_ptr<UIButtonComponent> buttonComponent, const std::string& text)
        {
            if (!buttonComponent)
            {
                return;
            }
            
            auto& funcs = GetEngineAPIFunctions();
            if (funcs.setButtonText)
            {
                funcs.setButtonText(buttonComponent, text);
            }
        }
        
        /**
         * @brief Set text component text (convenience method)
         * @param textComponent The UITextComponent to set text on
         * @param text The text to set
         */
        inline void SetTextComponentText(std::shared_ptr<UITextComponent> textComponent, const std::string& text)
        {
            if (!textComponent)
            {
                return;
            }
            
            auto& funcs = GetEngineAPIFunctions();
            if (funcs.setTextComponentText)
            {
                funcs.setTextComponentText(textComponent, text);
            }
        }
        
        // ============================================
        // Audio Functionality
        // ============================================
        
        /**
         * @brief Play audio source
         * @param audioSource The AudioSourceComponent to play
         */
        inline void PlayAudio(std::shared_ptr<AudioSourceComponent> audioSource)
        {
            if (!audioSource)
            {
                return;
            }
            
            auto& funcs = GetEngineAPIFunctions();
            if (funcs.playAudio)
            {
                funcs.playAudio(audioSource);
            }
        }
        
        /**
         * @brief Stop audio source
         * @param audioSource The AudioSourceComponent to stop
         */
        inline void StopAudio(std::shared_ptr<AudioSourceComponent> audioSource)
        {
            if (!audioSource)
            {
                return;
            }
            
            auto& funcs = GetEngineAPIFunctions();
            if (funcs.stopAudio)
            {
                funcs.stopAudio(audioSource);
            }
        }
        
        // ============================================
        // Input Functionality
        // ============================================
        
        /**
         * @brief Get the InputManager instance
         * @return Shared pointer to InputManager, or nullptr if not available
         */
        inline std::shared_ptr<InputManager> GetInputManager()
        {
            auto& funcs = GetEngineAPIFunctions();
            if (funcs.getInputManager)
            {
                return funcs.getInputManager();
            }
            return nullptr;
        }
        
        /**
         * @brief Show or hide the cursor
         * @param show True to show cursor, false to hide
         */
        inline void ShowCursor(bool show)
        {
            auto& funcs = GetEngineAPIFunctions();
            if (funcs.showCursor)
            {
                funcs.showCursor(show);
            }
        }
        
        /**
         * @brief Check if a key is currently pressed
         * @param inputManager The InputManager instance
         * @param key The key name (e.g., "W", "SHIFT", "SPACE")
         * @return True if the key is pressed, false otherwise
         */
        inline bool InputGetKeyDown(std::shared_ptr<InputManager> inputManager, const std::string& key)
        {
            if (!inputManager)
            {
                return false;
            }
            
            auto& funcs = GetEngineAPIFunctions();
            if (funcs.inputGetKeyDown)
            {
                return funcs.inputGetKeyDown(inputManager, key);
            }
            return false;
        }
        
        /**
         * @brief Lock or unlock the mouse cursor
         * @param inputManager The InputManager instance
         * @param lock True to lock mouse, false to unlock
         */
        inline void InputSetMouseLock(std::shared_ptr<InputManager> inputManager, bool lock)
        {
            if (!inputManager)
            {
                return;
            }
            
            auto& funcs = GetEngineAPIFunctions();
            if (funcs.inputSetMouseLock)
            {
                funcs.inputSetMouseLock(inputManager, lock);
            }
        }
        
        /**
         * @brief Check if the mouse moved this frame
         * @param inputManager The InputManager instance
         * @return True if mouse moved, false otherwise
         */
        inline bool InputGetMouseMove(std::shared_ptr<InputManager> inputManager)
        {
            if (!inputManager)
            {
                return false;
            }
            
            auto& funcs = GetEngineAPIFunctions();
            if (funcs.inputGetMouseMove)
            {
                return funcs.inputGetMouseMove(inputManager);
            }
            return false;
        }
        
        /**
         * @brief Get mouse motion delta (relative movement)
         * @param inputManager The InputManager instance
         * @param x Output parameter for X motion
         * @param y Output parameter for Y motion
         */
        inline void InputGetMouseXY(std::shared_ptr<InputManager> inputManager, int& x, int& y)
        {
            if (!inputManager)
            {
                x = 0;
                y = 0;
                return;
            }
            
            auto& funcs = GetEngineAPIFunctions();
            if (funcs.inputGetMouseXY)
            {
                funcs.inputGetMouseXY(inputManager, x, y);
            }
            else
            {
                x = 0;
                y = 0;
            }
        }
        
        // ============================================
        // Transform Component Functionality
        // ============================================
        
        /**
         * @brief Get the forward vector from a TransformComponent
         * @param transform The TransformComponent to get the forward vector from
         * @return The forward direction vector (normalized)
         */
        inline glm::vec3 TransformGetForward(std::shared_ptr<TransformComponent> transform)
        {
            if (!transform)
            {
                return glm::vec3(0.0f, 0.0f, -1.0f);
            }
            
            auto& funcs = GetEngineAPIFunctions();
            if (funcs.transformGetForward)
            {
                return funcs.transformGetForward(transform);
            }
            return glm::vec3(0.0f, 0.0f, -1.0f);
        }
        
        /**
         * @brief Get the right vector from a TransformComponent
         * @param transform The TransformComponent to get the right vector from
         * @return The right direction vector (normalized)
         */
        inline glm::vec3 TransformGetRight(std::shared_ptr<TransformComponent> transform)
        {
            if (!transform)
            {
                return glm::vec3(1.0f, 0.0f, 0.0f);
            }
            
            auto& funcs = GetEngineAPIFunctions();
            if (funcs.transformGetRight)
            {
                return funcs.transformGetRight(transform);
            }
            return glm::vec3(1.0f, 0.0f, 0.0f);
        }

        // ============================================
        // UI Object Lookup
        // ============================================

        /**
         * @brief Find a UIObject by name (e.g. "ScoreText")
         * @param name The exact name of the UIObject
         * @return Shared pointer to the UIObject, or nullptr if not found
         */
        inline std::shared_ptr<UIObject> GetUIObjectByName(const std::string& name)
        {
            if (name.empty())
            {
                return nullptr;
            }
            auto& funcs = GetEngineAPIFunctions();
            if (funcs.getUIObjectByName)
            {
                return funcs.getUIObjectByName(name);
            }
            return nullptr;
        }
        
        // ============================================
        // Internal API (for engine use only)
        // ============================================
        
        /**
         * @brief Initialize the Engine API with Core instance
         * This must be called by the engine before scripts can use the API
         * @internal
         */
        void Initialize(std::shared_ptr<Core> core);
        
        /**
         * @brief Shutdown the Engine API
         * This should be called when the engine shuts down
         * @internal
         */
        void Shutdown();
    }
}
