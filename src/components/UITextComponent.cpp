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
        // Sync transform on start
        SyncTransform();
        
        // Initialize font cache
        m_cachedFontSize = m_fontSize;
        m_cachedFontPath = m_fontPath;
        UpdateCachedFont();
    }

    void UITextComponent::OnUpdate(float deltaTime)
    {
        // Sync transform each frame to keep position/size updated
        SyncTransform();
    }

    void UITextComponent::OnDraw()
    {
        // Drawing is handled by UISystem
    }

    void UITextComponent::OnDestroy()
    {
        // Cleanup if needed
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
            // This allows ResourceManager to clean it up if no other components use it
            std::shared_ptr<Font> oldFont = m_cachedFont;
            m_cachedFontSize = fontSize;
            UpdateCachedFont();
            
            // Old font will be released when oldFont goes out of scope
            // If it was the last reference, ResourceManager can clean it up
        }
    }

    void UITextComponent::SetFontPath(const std::string& fontPath)
    {
        if (m_fontPath != fontPath)
        {
            // Release old font reference before updating
            // This allows ResourceManager to clean it up if no other components use it
            std::shared_ptr<Font> oldFont = m_cachedFont;
            m_fontPath = fontPath;
            m_cachedFontPath = fontPath;
            UpdateCachedFont();
            
            // Old font will be released when oldFont goes out of scope
            // If it was the last reference, ResourceManager can clean it up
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
            return 32;  // Fallback default
        }
        return m_fontSize;
    }

    unsigned int UITextComponent::GetStoredFontSize() const
    {
        return m_fontSize;  // Returns stored value (0 if using default)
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
        if (transform)
        {
            // Sync position and size from transform
            m_position = transform->GetPosition();
            m_size = transform->GetSize();
        }
    }

    void UITextComponent::UpdateCachedFont()
    {
        // Get UISystem to access font path and default font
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

        // Get actual font size (use default if 0)
        unsigned int actualFontSize = m_cachedFontSize;
        if (actualFontSize == 0)
        {
            actualFontSize = uiSystem->GetFontSize();
        }

        // If fontSize is 0 (and default is also 0), use default font
        if (actualFontSize == 0)
        {
            m_cachedFont = nullptr;  // Will use UISystem default
            m_renderScale = 0.5f;
            return;
        }

        // Use stored font path, or default if empty
        std::string fontPath = m_cachedFontPath.empty() ? "fonts/Roboto/Roboto-Regular.ttf" : m_cachedFontPath;

        // Get font through ResourceManager (cached by ResourceManager)
        auto& resourceManager = ResourceManager::GetInstance();
        m_cachedFont = resourceManager.GetFont(fontPath, actualFontSize);
        
        if (m_cachedFont && m_cachedFont->IsLoaded())
        {
            m_renderScale = 0.5f;
        }
        else
        {
            // Fallback to default font
            m_cachedFont = nullptr;
            m_renderScale = 0.5f;
        }
    }
}
