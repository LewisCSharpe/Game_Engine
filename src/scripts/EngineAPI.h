#pragma once

/**
 * @file EngineAPI.h
 * @brief Unity-like Engine API for scripts
 * 
 * This provides a clean interface for scripts to access engine functionality
 * without requiring direct linking to engine symbols. Similar to Unity's scripting API.
 * 
 * Usage in scripts:
 *   ENGINE::Engine::RequestReturnToEditor();
 *   ENGINE::Engine::SetPaused(true);
 *   bool paused = ENGINE::Engine::IsPaused();
 *   ENGINE::Engine::SetButtonText(buttonComponent, "New Text");
 * 
 * Note: Function pointers are registered at runtime when scripts are loaded.
 * This avoids linking issues between the scripts DLL and the main executable.
 */

#include <string>
#include <memory>

namespace ENGINE
{
    // Forward declarations
    class Core;
    class UIButtonComponent;
    class UITextComponent;
    class AudioSourceComponent;

    /**
     * @brief Unity-like Engine API namespace
     * Provides static methods for accessing engine functionality from scripts
     */
    namespace Engine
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
