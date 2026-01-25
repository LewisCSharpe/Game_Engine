#pragma once

#include <memory>
#include <string>
#include "EngineAPI.h"
#include "UIObject.h"
#include "UIButtonComponent.h"
#include "UITextComponent.h"

namespace ENGINE
{
    // Forward declarations
    class GameObject;

    /**
     * @brief Base class for all scripts that can be attached to GameObjects or UIObjects
     * Scripts provide custom behavior through lifecycle methods
     */
    class Script
    {
    public:
        Script() = default;
        virtual ~Script() = default;

        // Lifecycle methods - called by ScriptComponent
        virtual void OnStart() {}
        virtual void OnUpdate(float deltaTime) {}
        virtual void OnDestroy() {}

        // Button-specific lifecycle methods (for scripts attached to buttons)
        virtual void OnClick() {}  // Called when button is clicked
        virtual void OnRelease() {}  // Called when button is released

        // Physics collision callbacks (called by PhysicsSystem)
        virtual void OnCollisionEnter(std::shared_ptr<GameObject> other) {}  // Called when collision starts
        virtual void OnCollisionExit(std::shared_ptr<GameObject> other) {}   // Called when collision ends
        
        // Physics trigger callbacks (called by PhysicsSystem for trigger colliders)
        virtual void OnTriggerEnter(std::shared_ptr<GameObject> other) {}  // Called when trigger collision starts
        virtual void OnTriggerExit(std::shared_ptr<GameObject> other) {}   // Called when trigger collision ends

        // Set the GameObject this script is attached to
        void SetGameObject(std::shared_ptr<GameObject> gameObject) { m_gameObject = gameObject; }
        std::shared_ptr<GameObject> GetGameObject() const { return m_gameObject.lock(); }

        // Set the UIObject this script is attached to
        void SetUIObject(std::shared_ptr<UIObject> uiObject) { m_uiObject = uiObject; }
        std::shared_ptr<UIObject> GetUIObject() const { return m_uiObject.lock(); }

        // Helper methods for accessing UI components (inline to avoid linking issues)
        inline std::shared_ptr<UIButtonComponent> GetUIButtonComponent() const
        {
            auto uiObject = GetUIObject();
            if (uiObject)
            {
                return uiObject->GetComponent<UIButtonComponent>();
            }
            return nullptr;
        }
        
        inline std::shared_ptr<UITextComponent> GetUITextComponent() const
        {
            auto uiObject = GetUIObject();
            if (uiObject)
            {
                return uiObject->GetComponent<UITextComponent>();
            }
            return nullptr;
        }
        
        // Convenience methods for setting UI text (inline to avoid linking issues)
        inline void SetButtonText(const std::string& text)
        {
            auto button = GetUIButtonComponent();
            if (button)
            {
                Engine::SetButtonText(button, text);
            }
        }
        
        inline void SetTextComponentText(const std::string& text)
        {
            auto textComponent = GetUITextComponent();
            if (textComponent)
            {
                Engine::SetTextComponentText(textComponent, text);
            }
        }

    protected:
        std::weak_ptr<GameObject> m_gameObject;
        std::weak_ptr<UIObject> m_uiObject;
    };
}
