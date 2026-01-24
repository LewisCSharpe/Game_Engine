#include "UIButtonComponent.h"
#include "UIObject.h"
#include "InputManager.h"
#include "Shader.h"
#include "Core.h"
#include "UISystem.h"
#include "WindowSystem.h"
#include "ResourceManager.h"
#include "Font.h"
#include "Script.h"
#include "ScriptRegistry.h"

namespace ENGINE
{
    UIButtonComponent::UIButtonComponent()
        : m_button(std::make_shared<GUIButton>())
        , m_cachedFont(nullptr)
        , m_cachedFontSize(0)
        , m_fontPath("fonts/Roboto/Roboto-Regular.ttf")  // Default font
        , m_cachedFontPath("")
        , m_renderScale(0.5f)
        , m_textColor(1.0f, 1.0f, 1.0f, 1.0f)  // White text by default
        , m_scriptTypeName("")
    {
    }

    UIButtonComponent::~UIButtonComponent()
    {
    }

    void UIButtonComponent::OnStart()
    {
        // Sync transform to button on start
        SyncTransformToButton();
        
        // Initialize font cache
        m_cachedFontSize = GetFontSize();
        m_cachedFontPath = m_fontPath;
        UpdateCachedFont();
        
        // Initialize script if set
        UpdateScriptInstance();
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
        
        // Update script if it exists
        if (m_scriptInstance)
        {
            m_scriptInstance->OnUpdate(deltaTime);
        }
    }

    void UIButtonComponent::OnDraw()
    {
        // Drawing is handled by UISystem, which will call Render on the GUIButton
        // This method can be used for additional drawing if needed
    }

    void UIButtonComponent::OnDestroy()
    {
        // Cleanup script instance
        // Check if script instance is still valid before calling OnDestroy
        // (DLL may have been unloaded, making the vtable invalid)
        if (m_scriptInstance)
        {
            try
            {
                m_scriptInstance->OnDestroy();
            }
            catch (...)
            {
                // DLL may have been unloaded, ignore errors during cleanup
            }
            m_scriptInstance.reset();
        }
        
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
        unsigned int oldSize = m_cachedFontSize;
        
        if (m_button)
        {
            m_button->SetFontSize(fontSize);
        }
        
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

    void UIButtonComponent::SetFontPath(const std::string& fontPath)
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

    const std::string& UIButtonComponent::GetFontPath() const
    {
        return m_fontPath;
    }

    unsigned int UIButtonComponent::GetFontSize() const
    {
        if (m_button)
        {
            unsigned int fontSize = m_button->GetFontSize();
            // Return actual font size (default if 0)
            if (fontSize == 0)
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
            return fontSize;
        }
        return 32;  // Fallback default
    }

    unsigned int UIButtonComponent::GetStoredFontSize() const
    {
        if (m_button)
        {
            return m_button->GetFontSize();  // Returns stored value (0 if using default)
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

    void UIButtonComponent::SetOnRelease(std::function<void()> callback)
    {
        if (m_button)
        {
            m_button->SetOnRelease(callback);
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

    glm::vec4 UIButtonComponent::GetColor() const
    {
        if (m_button)
        {
            return m_button->GetColor();
        }
        return glm::vec4(0.3f, 0.3f, 0.7f, 1.0f);  // Default color
    }

    glm::vec4 UIButtonComponent::GetHoverColor() const
    {
        if (m_button)
        {
            return m_button->GetHoverColor();
        }
        return glm::vec4(0.4f, 0.4f, 0.8f, 1.0f);  // Default hover color
    }

    glm::vec4 UIButtonComponent::GetPressedColor() const
    {
        if (m_button)
        {
            return m_button->GetPressedColor();
        }
        return glm::vec4(0.2f, 0.2f, 0.6f, 1.0f);  // Default pressed color
    }

    void UIButtonComponent::SetTextColor(const glm::vec4& color)
    {
        m_textColor = color;
    }

    glm::vec4 UIButtonComponent::GetTextColor() const
    {
        return m_textColor;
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

    void UIButtonComponent::UpdateCachedFont()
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

    void UIButtonComponent::SetScriptTypeName(const std::string& scriptTypeName)
    {
        if (m_scriptTypeName != scriptTypeName)
        {
            m_scriptTypeName = scriptTypeName;
            UpdateScriptInstance();
        }
    }

    void UIButtonComponent::UpdateScriptInstance()
    {
        // Destroy old instance if it exists
        if (m_scriptInstance)
        {
            try
            {
                m_scriptInstance->OnDestroy();
            }
            catch (...)
            {
                // DLL may have been unloaded, ignore errors during cleanup
            }
            m_scriptInstance.reset();
        }

        // Clear old callbacks
        if (m_button)
        {
            m_button->SetOnClick(nullptr);
            m_button->SetOnRelease(nullptr);
        }

        // Create new instance if script type name is set
        if (!m_scriptTypeName.empty())
        {
            auto& registry = ScriptRegistry::GetInstance();
            if (registry.HasScript(m_scriptTypeName))
            {
                m_scriptInstance = registry.CreateScript(m_scriptTypeName);
                if (m_scriptInstance)
                {
                    // Get UIObject parent and set reference
                    auto parent = GetParent();
                    auto parentPtr = parent.lock();
                    if (parentPtr)
                    {
                        if (auto uiObject = std::dynamic_pointer_cast<UIObject>(parentPtr))
                        {
                            m_scriptInstance->SetUIObject(uiObject);
                            
                            // Call OnStart on the script
                            m_scriptInstance->OnStart();
                            
                            // Wire up button callbacks to script methods
                            if (m_button)
                            {
                                // Create lambda that calls script's OnClick
                                m_button->SetOnClick([this]() {
                                    if (m_scriptInstance)
                                    {
                                        m_scriptInstance->OnClick();
                                    }
                                });
                                
                                // Create lambda that calls script's OnRelease
                                m_button->SetOnRelease([this]() {
                                    if (m_scriptInstance)
                                    {
                                        m_scriptInstance->OnRelease();
                                    }
                                });
                            }
                        }
                    }
                }
            }
            else
            {
                std::cerr << "UIButtonComponent: Script '" << m_scriptTypeName << "' not found in registry" << std::endl;
            }
        }
    }
}
