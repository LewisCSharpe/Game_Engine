#pragma once

/**
 * Engine:: API
 * This provides a clean interface for scripts to access engine functionality
 * 
 * Usage in scripts:
 * ENGINE::API::RequestReturnToEditor();
 * ENGINE::API::SetPaused(true);
 * 
 * Function pointers are registered at runtime when scripts are loaded.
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
     * @brief Engine API namespace, Provides static methods for accessing engine functionality from scripts
     */
    namespace API
    {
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

        // Function pointer storage structure passed to scripts DLL at runtime to avoid linking issues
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

        inline EngineAPIFunctions& GetEngineAPIFunctions()
        {
            static EngineAPIFunctions s_engineAPIFunctions;
            return s_engineAPIFunctions;
        }
        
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
         * @brief Get delta time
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
            return true; 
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
        
        
        /**
         * @brief Set button text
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
         * @brief Set text component text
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
        
        
        /**
         * @brief Play audio source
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
        
        /**
         * @brief Get the InputManager instance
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
        
        
        /**
         * @brief Get the forward vector from a TransformComponent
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


        /**
         * @brief Find a UIObject by name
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
        
        /**
         * @brief Initialize the Engine API with Core instance
         */
        void Initialize(std::shared_ptr<Core> core);
        
        /**
         * @brief Shutdown the Engine API
         */
        void Shutdown();
    }
}
