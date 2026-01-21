#include "UISystem.h"
#include "UIObject.h"
#include "UIButtonComponent.h"
#include "UITextComponent.h"
#include "GUIButton.h"
#include "InputManager.h"
#include "Core.h"
#include "ResourceManager.h"
#include "Shader.h"
#include "TextRenderer.h"
#include "Font.h"
#include <iostream>
#include <set>

namespace ENGINE
{
    UISystem::UISystem()
        : m_initialized(false)
        , m_fontSize(32)
    {
    }

    UISystem::~UISystem()
    {
        Cleanup();
    }

    void UISystem::Initialize(CoreWeakPtr core)
    {
        if (m_initialized)
        {
            return;
        }

        m_core = core;

        // Load GUI shader
        auto& resourceManager = ResourceManager::GetInstance();
        m_guiShader = resourceManager.GetShader("GUI");
        
        if (!m_guiShader)
        {
            // Try to load the shader if it's not already loaded
            // The ResourceLoader should have loaded it, but if not, we'll create it
            try
            {
                auto shader = std::make_shared<Shader>(
                    "shaders/GUI-VS.vs",
                    "shaders/GUI-FS.fs"
                );
                resourceManager.RegisterShader("GUI", shader);
                m_guiShader = shader;
            }
            catch (const std::exception& e)
            {
                std::cerr << "UISystem: Failed to load GUI shader: " << e.what() << std::endl;
            }
        }

        // Initialize text renderer
        m_textRenderer = std::make_shared<TextRenderer>();
        m_textRenderer->Initialize();

        // Load default font (Roboto Regular) through ResourceManager
        m_fontPath = "fonts/Roboto/Roboto-Regular.ttf";
        m_fontSize = 32;
        m_defaultFont = resourceManager.GetFont(m_fontPath, m_fontSize);
        if (!m_defaultFont)
        {
            std::cerr << "UISystem: Warning - Failed to load default font" << std::endl;
        }
        else
        {
            m_textRenderer->SetFont(m_defaultFont);
            std::cout << "UISystem: Default font loaded successfully (size: " << m_fontSize << ")" << std::endl;
        }

        m_initialized = true;
        std::cout << "UISystem: Initialized successfully" << std::endl;
    }

    void UISystem::Update(std::shared_ptr<InputManager> inputManager, int screenWidth, int screenHeight)
    {
        if (!m_initialized) return;

        // Check for duplicate UIObjects (warn once per duplicate pair)
        static std::set<std::pair<size_t, size_t>> warnedDuplicates;
        for (size_t i = 0; i < m_uiObjects.size(); i++)
        {
            for (size_t j = i + 1; j < m_uiObjects.size(); j++)
            {
                if (m_uiObjects[i].get() == m_uiObjects[j].get())
                {
                    auto pair = std::make_pair(i, j);
                    if (warnedDuplicates.find(pair) == warnedDuplicates.end())
                    {
                        std::cerr << "WARNING: Duplicate UIObject found at indices " << i << " and " << j 
                                  << " (name: " << (m_uiObjects[i] ? m_uiObjects[i]->GetName() : "null") << ")" << std::endl;
                        warnedDuplicates.insert(pair);
                    }
                }
            }
        }
        
        for (auto& uiObject : m_uiObjects)
        {
            if (uiObject && uiObject->IsAlive())
            {
                uiObject->Update(0.0f);
            }
        }
    }

    void UISystem::BeginRender()
    {
        if (!m_initialized)
        {
            return;
        }

        // Set up UI rendering state
        // Disable depth testing for UI (usually rendered on top)
        glDisable(GL_DEPTH_TEST);
        
        // Enable blending for transparency
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }

    void UISystem::Render(int screenWidth, int screenHeight, float scaleX, float scaleY)
    {
        if (!m_initialized || !m_guiShader)
        {
            return;
        }

        // Render all UIObjects - each component handles its own rendering
        for (auto& uiObject : m_uiObjects)
        {
            if (!uiObject || !uiObject->IsAlive())
            {
                continue;
            }

            // Get UIButtonComponent if it exists
            auto buttonComponent = uiObject->GetComponent<UIButtonComponent>();
            if (buttonComponent)
            {
                auto button = buttonComponent->GetGUIButton();
                if (button)
                {
                    // Sync transform before rendering
                    buttonComponent->SyncTransformToButton();
                    
                    // Apply position scaling only (sizes remain constant)
                    if (scaleX != 1.0f || scaleY != 1.0f)
                    {
                        glm::vec2 originalPos = button->GetPosition();
                        
                        // Scale only position, not size
                        button->SetPosition(glm::vec2(originalPos.x * scaleX, originalPos.y * scaleY));
                        
                        button->Render(m_guiShader, screenWidth, screenHeight);
                        
                        // Restore original position
                        button->SetPosition(originalPos);
                    }
                    else
                    {
                        button->Render(m_guiShader, screenWidth, screenHeight);
                    }
                }
            }
        }

        // Render text labels on buttons
        if (m_textRenderer && m_defaultFont && m_defaultFont->IsLoaded())
        {
            for (auto& uiObject : m_uiObjects)
            {
                if (!uiObject || !uiObject->IsAlive())
                {
                    continue;
                }

                auto buttonComponent = uiObject->GetComponent<UIButtonComponent>();
                if (!buttonComponent)
                {
                    continue;
                }

                auto button = buttonComponent->GetGUIButton();
                if (!button)
                {
                    continue;
                }

                const std::string& text = button->GetText();
                if (text.empty())
                {
                    continue;
                }

                // Get font from cached font in component (more efficient)
                std::shared_ptr<Font> fontToUse = buttonComponent->GetCachedFont();
                float renderScale = buttonComponent->GetRenderScale();
                
                // Use default font if component doesn't have cached font
                if (!fontToUse)
                {
                    fontToUse = m_defaultFont;
                    renderScale = 0.5f;
                }
                
                if (!fontToUse || !fontToUse->IsLoaded())
                {
                    continue;
                }

                glm::vec2 buttonPos = button->GetPosition();
                glm::vec2 buttonSize = button->GetSize();
                
                // Apply position scaling only (sizes remain constant)
                if (scaleX != 1.0f || scaleY != 1.0f)
                {
                    buttonPos = glm::vec2(buttonPos.x * scaleX, buttonPos.y * scaleY);
                    // buttonSize remains unchanged - buttons keep their original size
                }
                
                // Calculate text position (centered on button)
                float textWidth = fontToUse->GetTextWidth(text, renderScale);
                int ascent = fontToUse->GetAscent();
                int descent = fontToUse->GetDescent();
                
                float buttonCenterY = buttonPos.y + buttonSize.y * 0.5f;
                float baselineY = buttonCenterY - (ascent + descent) * 0.5f * renderScale;
                float x = buttonPos.x + (buttonSize.x - textWidth) * 0.5f;
                
                // Get text color from component
                glm::vec4 textColor = buttonComponent->GetTextColor();
                
                m_textRenderer->SetFont(fontToUse);
                m_textRenderer->RenderText(text, glm::vec2(x, baselineY), renderScale, textColor, 
                                          screenWidth, screenHeight, m_guiShader);
            }
            
            m_textRenderer->SetFont(m_defaultFont);
        }
        
        // Render UITextComponents
        if (m_textRenderer && m_defaultFont && m_defaultFont->IsLoaded())
        {
            for (auto& uiObject : m_uiObjects)
            {
                if (!uiObject || !uiObject->IsAlive())
                {
                    continue;
                }

                auto textComponent = uiObject->GetComponent<UITextComponent>();
                if (!textComponent)
                {
                    continue;
                }

                const std::string& text = textComponent->GetText();
                if (text.empty())
                {
                    continue;
                }

                // Get font from cached font in component (more efficient)
                std::shared_ptr<Font> fontToUse = textComponent->GetCachedFont();
                float renderScale = textComponent->GetRenderScale();
                
                // Use default font if component doesn't have cached font
                if (!fontToUse)
                {
                    fontToUse = m_defaultFont;
                    renderScale = 0.5f;
                }
                
                if (!fontToUse || !fontToUse->IsLoaded())
                {
                    continue;
                }

                // Get position from UITransformComponent
                auto transform = uiObject->GetComponent<UITransformComponent>();
                if (!transform)
                {
                    continue;
                }

                glm::vec2 textPos = transform->GetPosition();
                glm::vec2 textSize = transform->GetSize();
                
                // Apply position scaling only (sizes remain constant)
                if (scaleX != 1.0f || scaleY != 1.0f)
                {
                    textPos = glm::vec2(textPos.x * scaleX, textPos.y * scaleY);
                }
                
                // Calculate text position (top-left aligned by default, can be customized later)
                float textWidth = fontToUse->GetTextWidth(text, renderScale);
                int ascent = fontToUse->GetAscent();
                int descent = fontToUse->GetDescent();
                
                // Position text at the transform position (bottom-left origin)
                float baselineY = textPos.y;
                float x = textPos.x;
                
                // Get color from component
                glm::vec4 textColor = textComponent->GetColor();
                
                m_textRenderer->SetFont(fontToUse);
                m_textRenderer->RenderText(text, glm::vec2(x, baselineY), renderScale, textColor, 
                                          screenWidth, screenHeight, m_guiShader);
            }
            
            m_textRenderer->SetFont(m_defaultFont);
        }
    }

    void UISystem::EndRender()
    {
        if (!m_initialized)
        {
            return;
        }

        // Restore rendering state
        glDisable(GL_BLEND);
        glEnable(GL_DEPTH_TEST);
    }

    void UISystem::AddUIObject(UIObjectPtr uiObject)
    {
        if (uiObject)
        {
            // Check for duplicates before adding
            for (const auto& existing : m_uiObjects)
            {
                if (existing.get() == uiObject.get())
                {
                    // Already in the list, don't add again
                    return;
                }
            }
            m_uiObjects.push_back(uiObject);
        }
    }

    void UISystem::RemoveUIObject(UIObjectPtr uiObject)
    {
        if (!uiObject)
        {
            return;
        }

        m_uiObjects.erase(
            std::remove_if(m_uiObjects.begin(), m_uiObjects.end(),
                [uiObject](const UIObjectPtr& obj) {
                    return obj.get() == uiObject.get();
                }),
            m_uiObjects.end()
        );
    }

    void UISystem::ClearUIObjects()
    {
        // Clear all UIObjects - this is called when switching contexts
        // New UIObjects will be created with fresh state
        m_uiObjects.clear();
    }

    bool UISystem::SetFontSize(unsigned int fontSize)
    {
        if (fontSize == 0)
        {
            std::cerr << "UISystem: Invalid font size (must be > 0)" << std::endl;
            return false;
        }

        m_fontSize = fontSize;

        // Get font with new size through ResourceManager
        if (m_fontPath.empty())
        {
            std::cerr << "UISystem: No font path set, cannot get font" << std::endl;
            return false;
        }

        auto& resourceManager = ResourceManager::GetInstance();
        auto newFont = resourceManager.GetFont(m_fontPath, m_fontSize);
        if (!newFont)
        {
            std::cerr << "UISystem: Failed to get font with size " << fontSize << std::endl;
            return false;
        }

        // Update font and set it in text renderer (ResourceManager handles caching)
        m_defaultFont = newFont;
        if (m_textRenderer)
        {
            m_textRenderer->SetFont(m_defaultFont);
        }

        std::cout << "UISystem: Font reloaded with size " << fontSize << std::endl;
        return true;
    }

    std::shared_ptr<Font> UISystem::GetOrCreateFont(unsigned int fontSize)
    {
        if (fontSize == 0)
        {
            return m_defaultFont;
        }

        // Get font through ResourceManager (handles caching automatically)
        if (m_fontPath.empty())
        {
            std::cerr << "UISystem: No font path set, cannot get font at size " << fontSize << std::endl;
            return m_defaultFont;
        }

        auto& resourceManager = ResourceManager::GetInstance();
        auto font = resourceManager.GetFont(m_fontPath, fontSize);
        if (!font)
        {
            std::cerr << "UISystem: Failed to get font at size " << fontSize << ", using default" << std::endl;
            return m_defaultFont;
        }

        return font;
    }

    void UISystem::Cleanup()
    {
        m_uiObjects.clear();
        m_guiShader.reset();
        if (m_textRenderer)
        {
            m_textRenderer->Cleanup();
        }
        m_textRenderer.reset();
        m_defaultFont.reset();
        // Font cache is managed by ResourceManager, no need to clear here
        m_initialized = false;
    }

    void UISystem::CleanupUnusedFonts()
    {
        if (!m_initialized)
        {
            return;
        }

        // Tell ResourceManager to clean up fonts that are no longer referenced
        // This will remove fonts that only ResourceManager holds (use_count == 1)
        auto& resourceManager = ResourceManager::GetInstance();
        resourceManager.CleanupUnusedFonts();
    }
}
