#include "EngineAPI.h"
#include "Core.h"
#include "UIObject.h"
#include "UIButtonComponent.h"
#include "UITextComponent.h"
#include "AudioSourceComponent.h"
#include "InputManager.h"
#include "TransformComponent.h"
#include <iostream>

namespace ENGINE
{
    namespace API
    {
        // The engine sets the function pointers in the scripts DLL via RegisterEngineAPI

        // Internal storage for Core instance
        static std::weak_ptr<Core> s_core;

        // implementation functions (calld through function pointers)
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

        static std::shared_ptr<InputManager> Impl_GetInputManager()
        {
            if (auto core = s_core.lock())
            {
                return core->GetInputManager();
            }
            return nullptr;
        }

        static void Impl_ShowCursor(bool show)
        {
            if (auto core = s_core.lock())
            {
                if (auto inputManager = core->GetInputManager())
                {
                    inputManager->ShowCursor(show);
                }
            }
        }

        static bool Impl_InputGetKeyDown(std::shared_ptr<InputManager> inputManager, const std::string& key)
        {
            if (inputManager)
            {
                return inputManager->GetKeyDown(key);
            }
            return false;
        }

        static void Impl_InputSetMouseLock(std::shared_ptr<InputManager> inputManager, bool lock)
        {
            if (inputManager)
            {
                inputManager->SetMouseLock(lock);
            }
        }

        static bool Impl_InputGetMouseMove(std::shared_ptr<InputManager> inputManager)
        {
            if (inputManager)
            {
                return inputManager->GetMouseMove();
            }
            return false;
        }

        static void Impl_InputGetMouseXY(std::shared_ptr<InputManager> inputManager, int& x, int& y)
        {
            if (inputManager)
            {
                auto mouseXY = inputManager->GetMouseXY();
                x = mouseXY.x;
                y = mouseXY.y;
            }
            else
            {
                x = 0;
                y = 0;
            }
        }

        static glm::vec3 Impl_TransformGetForward(std::shared_ptr<TransformComponent> transform)
        {
            if (transform)
            {
                return transform->GetForward();
            }
            return glm::vec3(0.0f, 0.0f, -1.0f);
        }

        static glm::vec3 Impl_TransformGetRight(std::shared_ptr<TransformComponent> transform)
        {
            if (transform)
            {
                return transform->GetRight();
            }
            return glm::vec3(1.0f, 0.0f, 0.0f);
        }

        static std::shared_ptr<UIObject> Impl_GetUIObjectByName(const std::string& name)
        {
            if (auto core = s_core.lock())
            {
                return core->GetUIObjectByName(name);
            }
            return nullptr;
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
            funcs.getInputManager = Impl_GetInputManager;
            funcs.showCursor = Impl_ShowCursor;
            funcs.inputGetKeyDown = Impl_InputGetKeyDown;
            funcs.inputSetMouseLock = Impl_InputSetMouseLock;
            funcs.inputGetMouseMove = Impl_InputGetMouseMove;
            funcs.inputGetMouseXY = Impl_InputGetMouseXY;
            funcs.transformGetForward = Impl_TransformGetForward;
            funcs.transformGetRight = Impl_TransformGetRight;
            funcs.getUIObjectByName = Impl_GetUIObjectByName;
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
            funcs.getInputManager = nullptr;
            funcs.showCursor = nullptr;
            funcs.inputGetKeyDown = nullptr;
            funcs.inputSetMouseLock = nullptr;
            funcs.inputGetMouseMove = nullptr;
            funcs.inputGetMouseXY = nullptr;
            funcs.transformGetForward = nullptr;
            funcs.transformGetRight = nullptr;
            funcs.getUIObjectByName = nullptr;
            
            s_core.reset();
        }
    }
}
