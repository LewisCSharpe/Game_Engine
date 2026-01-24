#include "UITextComponent.h"
#include "UIObject.h"
#include "UITransformComponent.h"
#include "Core.h"
#include "UISystem.h"
#include "ResourceManager.h"
#include "Font.h"

namespace ENGINE
{
    UITextComponent::UITextComponent()
        : m_text("Text")
        , m_fontSize(0)  // 0 = use default from UISystem
        , m_fontPath("fonts/Roboto/Roboto-Regular.ttf")  // Default font
        , m_color(1.0f, 1.0f, 1.0f, 1.0f)  // White
        , m_position(0.0f, 0.0f)
        , m_size(0.0f, 0.0f)
        , m_cachedFont(nullptr)
        , m_cachedFontSize(0)
        , m_cachedFontPath("")
        , m_renderScale(0.5f)
    {
    }

    UITextComponent::~UITextComponent()
    {
    }

    void UITextComponent::OnStart()
    {
        SyncTransform();
        
        m_cachedFontSize = m_fontSize;
        m_cachedFontPath = m_fontPath;
        UpdateCachedFont();
    }

    void UITextComponent::OnUpdate(float deltaTime)
    {
        SyncTransform();
    }

    void UITextComponent::OnDraw()
    {
        // Drawing is handled by UISystem
    }

    void UITextComponent::OnDestroy()
    {

    }

    void UITextComponent::SetText(const std::string& text)
    {
        m_text = text;
    }

    const std::string& UITextComponent::GetText() const
    {
        return m_text;
    }

    void UITextComponent::SetFontSize(unsigned int fontSize)
    {
        unsigned int oldSize = m_cachedFontSize;
        
        m_fontSize = fontSize;
        
        // Update cached font if size changed
        if (m_cachedFontSize != fontSize)
        {
            // Release old font reference before updating
            // this allows resourceManager to clean it up if no other components use it
            std::shared_ptr<Font> oldFont = m_cachedFont;
            m_cachedFontSize = fontSize;
            UpdateCachedFont();
            
            // old font should be released when oldFont goes out of scope
        }
    }

    void UITextComponent::SetFontPath(const std::string& fontPath)
    {
        if (m_fontPath != fontPath)
        {
            // Release old font reference before updating
            // this allows resourceManager to clean it up if no other components use it
            std::shared_ptr<Font> oldFont = m_cachedFont;
            m_fontPath = fontPath;
            m_cachedFontPath = fontPath;
            UpdateCachedFont();
            
            // old font should be released when oldFont goes out of scope
        }
    }

    const std::string& UITextComponent::GetFontPath() const
    {
        return m_fontPath;
    }

    unsigned int UITextComponent::GetFontSize() const
    {
        // Return actual font size (default if 0)
        if (m_fontSize == 0)
        {
            // Get default from UISystem
            auto parent = GetParent().lock();
            if (parent)
            {
                auto uiObject = std::dynamic_pointer_cast<UIObject>(parent);
                if (uiObject)
                {
                    auto core = uiObject->GetCore();
                    if (core)
                    {
                        auto uiSystem = core->GetUISystem();
                        if (uiSystem)
                        {
                            return uiSystem->GetFontSize();
                        }
                    }
                }
            }
        }
        return m_fontSize;
    }

    unsigned int UITextComponent::GetStoredFontSize() const
    {
        return m_fontSize;  
    }

    void UITextComponent::SetColor(const glm::vec4& color)
    {
        m_color = color;
    }

    glm::vec4 UITextComponent::GetColor() const
    {
        return m_color;
    }

    void UITextComponent::SyncTransform()
    {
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

        auto transform = uiObject->GetComponent<UITransformComponent>();
        if (transform)
        {
            m_position = transform->GetPosition();
            m_size = transform->GetSize();
        }
    }

    void UITextComponent::UpdateCachedFont()
    {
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

        auto core = uiObject->GetCore();
        if (!core)
        {
            return;
        }

        auto uiSystem = core->GetUISystem();
        if (!uiSystem || !uiSystem->IsInitialized())
        {
            return;
        }

        unsigned int actualFontSize = m_cachedFontSize;
        if (actualFontSize == 0)
        {
            actualFontSize = uiSystem->GetFontSize();
        }

        if (actualFontSize == 0)
        {
            m_cachedFont = nullptr; 
            m_renderScale = 0.5f;
            return;
        }

        std::string fontPath = m_cachedFontPath.empty() ? "fonts/Roboto/Roboto-Regular.ttf" : m_cachedFontPath;

        auto& resourceManager = ResourceManager::GetInstance();
        m_cachedFont = resourceManager.GetFont(fontPath, actualFontSize);
        
        if (m_cachedFont && m_cachedFont->IsLoaded())
        {
            m_renderScale = 0.5f;
        }
        else
        {
            m_cachedFont = nullptr;
            m_renderScale = 0.5f;
        }
    }
}
