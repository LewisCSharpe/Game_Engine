#include "UISystem.h"
#include "GUIButton.h"
#include "InputManager.h"
#include "Core.h"
#include "ResourceManager.h"
#include "Shader.h"
#include <iostream>

namespace ENGINE
{
    UISystem::UISystem()
        : m_initialized(false)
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

        // Create default buttons (pause and exit)
        CreateDefaultButtons();

        m_initialized = true;
        std::cout << "UISystem: Initialized successfully" << std::endl;
    }

    void UISystem::CreateDefaultButtons()
    {
        // Pause button (bottom-left)
        auto pauseButton = std::make_shared<GUIButton>();
        pauseButton->SetPosition(glm::vec2(20.0f, 20.0f));
        pauseButton->SetSize(glm::vec2(120.0f, 40.0f));
        pauseButton->SetText("PAUSE");
        pauseButton->SetColor(glm::vec4(0.3f, 0.5f, 0.3f, 1.0f));
        pauseButton->SetHoverColor(glm::vec4(0.4f, 0.6f, 0.4f, 1.0f));
        pauseButton->SetPressedColor(glm::vec4(0.2f, 0.4f, 0.2f, 1.0f));
        
        if (!m_core.expired())
        {
            pauseButton->SetOnClick([this]() {
                auto core = m_core.lock();
                if (core)
                {
                    core->SetPaused(!core->IsPaused());
                }
            });
        }
        
        m_buttons.push_back(pauseButton);

        // Exit button (bottom-right) - position will be set in Update based on screen size
        auto exitButton = std::make_shared<GUIButton>();
        exitButton->SetSize(glm::vec2(100.0f, 40.0f));
        exitButton->SetText("EXIT");
        exitButton->SetColor(glm::vec4(0.7f, 0.3f, 0.3f, 1.0f));
        exitButton->SetHoverColor(glm::vec4(0.8f, 0.4f, 0.4f, 1.0f));
        exitButton->SetPressedColor(glm::vec4(0.6f, 0.2f, 0.2f, 1.0f));
        
        if (!m_core.expired())
        {
            exitButton->SetOnClick([this]() {
                auto core = m_core.lock();
                if (core)
                {
                    core->Stop();
                }
            });
        }
        
        m_buttons.push_back(exitButton);
    }

    void UISystem::Update(std::shared_ptr<InputManager> inputManager, int screenWidth, int screenHeight)
    {
        if (!m_initialized) return;

        // Update exit button position (bottom-right)
        if (m_buttons.size() >= 2)
        {
            auto exitButton = m_buttons[1];
            float padding = 20.0f;
            exitButton->SetPosition(glm::vec2(
                screenWidth - exitButton->GetSize().x - padding,
                padding
            ));
        }

        // Update pause button text based on pause state
        if (m_buttons.size() >= 1 && !m_core.expired())
        {
            auto core = m_core.lock();
            if (core)
            {
                auto pauseButton = m_buttons[0];
                if (core->IsPaused())
                {
                    pauseButton->SetText("RESUME");
                }
                else
                {
                    pauseButton->SetText("PAUSE");
                }
            }
        }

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

        // TODO: Render text labels on buttons
        // For now, buttons are rendered without text overlay
        // Text rendering can be added later with proper font support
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

    void UISystem::Cleanup()
    {
        m_buttons.clear();
        m_guiShader.reset();
        m_initialized = false;
    }
}
