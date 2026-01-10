#include "UISystem.h"
#include "GUIButton.h"
#include "InputManager.h"
#include "Core.h"
#include "ResourceManager.h"
#include "Shader.h"
#include "TextRenderer.h"
#include "Font.h"
#include <iostream>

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

        // Load default font (Roboto Regular)
        m_fontPath = "fonts/Roboto/Roboto-Regular.ttf";
        m_fontSize = 32;
        m_defaultFont = std::make_shared<Font>();
        if (!m_defaultFont->Load(m_fontPath, m_fontSize))
        {
            std::cerr << "UISystem: Warning - Failed to load default font" << std::endl;
        }
        else
        {
            // Cache the default font
            m_fontCache[m_fontSize] = m_defaultFont;
            m_textRenderer->SetFont(m_defaultFont);
            std::cout << "UISystem: Default font loaded successfully (size: " << m_fontSize << ")" << std::endl;
        }

        m_initialized = true;
        std::cout << "UISystem: Initialized successfully" << std::endl;
    }

    void UISystem::Update(std::shared_ptr<InputManager> inputManager, int screenWidth, int screenHeight)
    {
        if (!m_initialized) return;

        // Update all buttons
        for (auto& button : m_buttons)
        {
            button->Update(inputManager.get(), screenWidth, screenHeight);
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

    void UISystem::Render(int screenWidth, int screenHeight)
    {
        if (!m_initialized || !m_guiShader)
        {
            return;
        }

        // Render all buttons
        for (auto& button : m_buttons)
        {
            button->Render(m_guiShader, screenWidth, screenHeight);
        }

        // Render text labels on buttons
        if (m_textRenderer && m_defaultFont && m_defaultFont->IsLoaded())
        {
            for (auto& button : m_buttons)
            {
                const std::string& text = button->GetText();
                if (!text.empty())
                {
                    // Get font for this button (use custom size if set, otherwise default)
                    unsigned int buttonFontSize = button->GetFontSize();
                    std::shared_ptr<Font> fontToUse;
                    float renderScale = 1.0f; // Render at native font size
                    
                    if (buttonFontSize > 0 && buttonFontSize != m_fontSize)
                    {
                        // Use custom font size
                        fontToUse = GetOrCreateFont(buttonFontSize);
                        if (!fontToUse || !fontToUse->IsLoaded())
                        {
                            // Fallback to default if custom font failed to load
                            fontToUse = m_defaultFont;
                            renderScale = 0.5f; // Use default scale for default font
                        }
                        // Use renderScale = 1.0f for custom font (native size)
                    }
                    else
                    {
                        // Use default font with default scale
                        fontToUse = m_defaultFont;
                        renderScale = 0.5f; // Scale down default font
                    }
                    
                    if (fontToUse && fontToUse->IsLoaded())
                    {
                        glm::vec2 buttonPos = button->GetPosition();
                        glm::vec2 buttonSize = button->GetSize();
                        
                        // Calculate text position (centered on button)
                        float textWidth = fontToUse->GetTextWidth(text, renderScale);
                        
                        // Get font metrics for proper baseline positioning
                        int ascent = fontToUse->GetAscent();
                        int descent = fontToUse->GetDescent();
                        
                        // Calculate baseline position to center text vertically in the button
                        // Text extends from (baselineY + descent*scale) to (baselineY + ascent*scale)
                        // where descent is negative (below baseline) and ascent is positive (above baseline)
                        // Text center = baselineY + (ascent + descent) * 0.5 * scale
                        // Button center = buttonPos.y + buttonSize.y * 0.5f
                        // For centering: textCenter = buttonCenter
                        // Therefore: baselineY = buttonCenterY - (ascent + descent) * 0.5 * scale
                        float buttonCenterY = buttonPos.y + buttonSize.y * 0.5f;
                        float baselineY = buttonCenterY - (ascent + descent) * 0.5f * renderScale;
                        
                        // Center horizontally
                        float x = buttonPos.x + (buttonSize.x - textWidth) * 0.5f;
                        
                        // Set font in text renderer for this button
                        m_textRenderer->SetFont(fontToUse);
                        
                        // Render text in white (y is the baseline position)
                        m_textRenderer->RenderText(text, glm::vec2(x, baselineY), renderScale, glm::vec4(1.0f, 1.0f, 1.0f, 1.0f), 
                                                  screenWidth, screenHeight, m_guiShader);
                    }
                }
            }
            
            // Restore default font after rendering all buttons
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

    void UISystem::AddButton(std::shared_ptr<GUIButton> button)
    {
        m_buttons.push_back(button);
    }

    bool UISystem::SetFontSize(unsigned int fontSize)
    {
        if (fontSize == 0)
        {
            std::cerr << "UISystem: Invalid font size (must be > 0)" << std::endl;
            return false;
        }

        m_fontSize = fontSize;

        // Reload font with new size
        if (m_fontPath.empty())
        {
            std::cerr << "UISystem: No font path set, cannot reload font" << std::endl;
            return false;
        }

        // Create new font instance with new size
        auto newFont = std::make_shared<Font>();
        if (!newFont->Load(m_fontPath, m_fontSize))
        {
            std::cerr << "UISystem: Failed to reload font with size " << fontSize << std::endl;
            return false;
        }

        // Update font cache
        m_fontCache[m_fontSize] = newFont;

        // Update font and set it in text renderer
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

        // Check if we already have this font size cached
        auto it = m_fontCache.find(fontSize);
        if (it != m_fontCache.end())
        {
            return it->second;
        }

        // Create and cache a new font at this size
        if (m_fontPath.empty())
        {
            std::cerr << "UISystem: No font path set, cannot create font at size " << fontSize << std::endl;
            return m_defaultFont;
        }

        auto newFont = std::make_shared<Font>();
        if (!newFont->Load(m_fontPath, fontSize))
        {
            std::cerr << "UISystem: Failed to load font at size " << fontSize << ", using default" << std::endl;
            return m_defaultFont;
        }

        // Cache the font
        m_fontCache[fontSize] = newFont;
        std::cout << "UISystem: Created and cached font at size " << fontSize << std::endl;

        return newFont;
    }

    void UISystem::Cleanup()
    {
        m_buttons.clear();
        m_guiShader.reset();
        if (m_textRenderer)
        {
            m_textRenderer->Cleanup();
        }
        m_textRenderer.reset();
        m_defaultFont.reset();
        m_fontCache.clear(); // Clear font cache
        m_initialized = false;
    }
}
