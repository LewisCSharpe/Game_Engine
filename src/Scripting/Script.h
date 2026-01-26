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
     */
    class Script
    {
    public:
        Script() = default;
        virtual ~Script() = default;

        /**
         * @brief Called when script starts
         */
        virtual void OnStart() {}
        /**
         * @brief Called every frame
         */
        virtual void OnUpdate(float deltaTime) {}
        /**
         * @brief Called when script is destroyed
         */
        virtual void OnDestroy() {}

        /**
         * @brief Called when button is clicked
         */
        virtual void OnClick() {}
        /**
         * @brief Called when button is released
         */
        virtual void OnRelease() {}

        /**
         * @brief Called when collision starts
         */
        virtual void OnCollisionEnter(std::shared_ptr<GameObject> other) {}
        /**
         * @brief Called when collision ends
         */
        virtual void OnCollisionExit(std::shared_ptr<GameObject> other) {}
        
        /**
         * @brief Called when trigger collision starts
         */
        virtual void OnTriggerEnter(std::shared_ptr<GameObject> other) {}
        /**
         * @brief Called when trigger collision ends
         */
        virtual void OnTriggerExit(std::shared_ptr<GameObject> other) {}

        /**
         * @brief Set GameObject this script is attached to
         */
        void SetGameObject(std::shared_ptr<GameObject> gameObject) { m_gameObject = gameObject; }
        /**
         * @brief Get GameObject this script is attached to
         */
        std::shared_ptr<GameObject> GetGameObject() const { return m_gameObject.lock(); }

        /**
         * @brief Set UIObject this script is attached to
         */
        void SetUIObject(std::shared_ptr<UIObject> uiObject) { m_uiObject = uiObject; }
        /**
         * @brief Get UIObject this script is attached to
         */
        std::shared_ptr<UIObject> GetUIObject() const { return m_uiObject.lock(); }

        /**
         * @brief Get UIButtonComponent from attached UIObject
         */
        inline std::shared_ptr<UIButtonComponent> GetUIButtonComponent() const
        {
            auto uiObject = GetUIObject();
            if (uiObject)
            {
                return uiObject->GetComponent<UIButtonComponent>();
            }
            return nullptr;
        }
        
        /**
         * @brief Get UITextComponent from attached UIObject
         */
        inline std::shared_ptr<UITextComponent> GetUITextComponent() const
        {
            auto uiObject = GetUIObject();
            if (uiObject)
            {
                return uiObject->GetComponent<UITextComponent>();
            }
            return nullptr;
        }
        
        /**
         * @brief Set button text
         */
        inline void SetButtonText(const std::string& text)
        {
            auto button = GetUIButtonComponent();
            if (button)
            {
                API::SetButtonText(button, text);
            }
        }
        
        /**
         * @brief Set text component text
         */
        inline void SetTextComponentText(const std::string& text)
        {
            auto textComponent = GetUITextComponent();
            if (textComponent)
            {
                API::SetTextComponentText(textComponent, text);
            }
        }

    protected:
        std::weak_ptr<GameObject> m_gameObject;
        std::weak_ptr<UIObject> m_uiObject;
    };
}
