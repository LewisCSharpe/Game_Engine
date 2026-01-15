#include "UIButtonComponent.h"
#include "UIObject.h"
#include "InputManager.h"
#include "Shader.h"
#include "Core.h"
#include "UISystem.h"
#include "WindowSystem.h"

namespace ENGINE
{
    UIButtonComponent::UIButtonComponent()
        : m_button(std::make_shared<GUIButton>())
    {
    }

    UIButtonComponent::~UIButtonComponent()
    {
    }

    void UIButtonComponent::OnStart()
    {
        // Sync transform to button on start
        SyncTransformToButton();
    }

    void UIButtonComponent::OnUpdate(float deltaTime)
    {
        // Get Entity parent and cast to UIObject
        auto parent = GetParent().lock();
        if (!parent)
        {
            return;
        }

        // Get UITransformComponent - parent should be UIObject
        auto uiObject = std::dynamic_pointer_cast<UIObject>(parent);
        if (!uiObject)
        {
            return;
        }

        auto transform = uiObject->GetComponent<UITransformComponent>();
        if (transform)
        {
            // Sync transform to button position/size
            SyncTransformToButton();
        }

        // Update button state
        auto core = uiObject->GetCore();
        if (core)
        {
            auto inputManager = core->GetInputManager();
            auto windowSystem = core->GetWindowSystem();
            if (inputManager && windowSystem)
            {
                m_button->Update(inputManager.get(), windowSystem->GetWidth(), windowSystem->GetHeight());
            }
        }
    }

    void UIButtonComponent::OnDraw()
    {
        // Drawing is handled by UISystem, which will call Render on the GUIButton
        // This method can be used for additional drawing if needed
    }

    void UIButtonComponent::OnDestroy()
    {
        // Cleanup handled by GUIButton destructor
    }

    void UIButtonComponent::SetText(const std::string& text)
    {
        if (m_button)
        {
            m_button->SetText(text);
        }
    }

    const std::string& UIButtonComponent::GetText() const
    {
        if (m_button)
        {
            return m_button->GetText();
        }
        static std::string empty;
        return empty;
    }

    void UIButtonComponent::SetFontSize(unsigned int fontSize)
    {
        if (m_button)
        {
            m_button->SetFontSize(fontSize);
        }
    }

    unsigned int UIButtonComponent::GetFontSize() const
    {
        if (m_button)
        {
            return m_button->GetFontSize();
        }
        return 0;
    }

    void UIButtonComponent::SetOnClick(std::function<void()> callback)
    {
        if (m_button)
        {
            m_button->SetOnClick(callback);
        }
    }

    void UIButtonComponent::SetColor(const glm::vec4& color)
    {
        if (m_button)
        {
            m_button->SetColor(color);
        }
    }

    void UIButtonComponent::SetHoverColor(const glm::vec4& color)
    {
        if (m_button)
        {
            m_button->SetHoverColor(color);
        }
    }

    void UIButtonComponent::SetPressedColor(const glm::vec4& color)
    {
        if (m_button)
        {
            m_button->SetPressedColor(color);
        }
    }

    bool UIButtonComponent::IsHovered() const
    {
        if (m_button)
        {
            return m_button->IsHovered();
        }
        return false;
    }

    bool UIButtonComponent::IsPressed() const
    {
        if (m_button)
        {
            return m_button->IsPressed();
        }
        return false;
    }

    void UIButtonComponent::SyncTransformToButton()
    {
        // Get Entity parent and cast to UIObject
        auto parent = GetParent().lock();
        if (!parent)
        {
            return;
        }

        auto uiObject = std::dynamic_pointer_cast<UIObject>(parent);
        if (!uiObject)
        {
            return;
        }

        // Get UITransformComponent
        auto transform = uiObject->GetComponent<UITransformComponent>();
        if (transform && m_button)
        {
            // Sync position and size from transform to button
            m_button->SetPosition(transform->GetPosition());
            m_button->SetSize(transform->GetSize());
        }
    }
}
