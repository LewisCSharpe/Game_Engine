#include "EngineAPI.h"
#include "Core.h"
#include "UIButtonComponent.h"
#include "UITextComponent.h"
#include "AudioSourceComponent.h"
#include <iostream>

namespace ENGINE
{
    namespace Engine
    {
        // GetEngineAPIFunctions is now inline in the header
        // Each module (main executable and scripts DLL) has its own instance
        // The engine sets the function pointers in the scripts DLL via RegisterEngineAPI

        // Internal storage for Core instance
        static std::weak_ptr<Core> s_core;

        // Implementation functions (called through function pointers)
        static void Impl_RequestReturnToEditor()
        {
            if (auto core = s_core.lock())
            {
                core->RequestReturnToEditor();
            }
        }

        static void Impl_SetPaused(bool paused)
        {
            if (auto core = s_core.lock())
            {
                core->SetPaused(paused);
            }
        }

        static bool Impl_IsPaused()
        {
            if (auto core = s_core.lock())
            {
                return core->IsPaused();
            }
            return false;
        }

        static float Impl_GetDeltaTime()
        {
            if (auto core = s_core.lock())
            {
                return core->GetDeltaTime();
            }
            return 0.0f;
        }

        static float Impl_GetCurrentTime()
        {
            if (auto core = s_core.lock())
            {
                return core->GetCurrentTime();
            }
            return 0.0f;
        }

        static bool Impl_IsEditorMode()
        {
            if (auto core = s_core.lock())
            {
                return core->IsEditorMode();
            }
            return true;
        }

        static bool Impl_IsRunning()
        {
            if (auto core = s_core.lock())
            {
                return core->IsRunning();
            }
            return false;
        }

        static void Impl_SetButtonText(std::shared_ptr<UIButtonComponent> buttonComponent, const std::string& text)
        {
            if (buttonComponent)
            {
                buttonComponent->SetText(text);
            }
        }

        static void Impl_SetTextComponentText(std::shared_ptr<UITextComponent> textComponent, const std::string& text)
        {
            if (textComponent)
            {
                textComponent->SetText(text);
            }
        }

        static void Impl_PlayAudio(std::shared_ptr<AudioSourceComponent> audioSource)
        {
            if (audioSource)
            {
                audioSource->Play();
            }
        }

        static void Impl_StopAudio(std::shared_ptr<AudioSourceComponent> audioSource)
        {
            if (audioSource)
            {
                audioSource->Stop();
            }
        }

        void Initialize(std::shared_ptr<Core> core)
        {
            s_core = core;
            
            // Set function pointers in the main executable's instance
            auto& funcs = GetEngineAPIFunctions();
            funcs.requestReturnToEditor = Impl_RequestReturnToEditor;
            funcs.setPaused = Impl_SetPaused;
            funcs.isPaused = Impl_IsPaused;
            funcs.getDeltaTime = Impl_GetDeltaTime;
            funcs.getCurrentTime = Impl_GetCurrentTime;
            funcs.isEditorMode = Impl_IsEditorMode;
            funcs.isRunning = Impl_IsRunning;
            funcs.setButtonText = Impl_SetButtonText;
            funcs.setTextComponentText = Impl_SetTextComponentText;
            funcs.playAudio = Impl_PlayAudio;
            funcs.stopAudio = Impl_StopAudio;
        }

        void Shutdown()
        {
            // Clear function pointers
            auto& funcs = GetEngineAPIFunctions();
            funcs.requestReturnToEditor = nullptr;
            funcs.setPaused = nullptr;
            funcs.isPaused = nullptr;
            funcs.getDeltaTime = nullptr;
            funcs.getCurrentTime = nullptr;
            funcs.isEditorMode = nullptr;
            funcs.isRunning = nullptr;
            funcs.setButtonText = nullptr;
            funcs.setTextComponentText = nullptr;
            funcs.playAudio = nullptr;
            funcs.stopAudio = nullptr;
            
            s_core.reset();
        }
    }
}
