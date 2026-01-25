// Pause button script implementation
// Toggles game pause state and updates button text

#include "PauseButtonScript.h"
#include "UserScriptInterface.h"
#include <iostream>

namespace ENGINE
{
    PauseButtonScript::PauseButtonScript()
        : m_lastPauseState(false)
    {
    }

    void PauseButtonScript::OnStart()
    {
        // Initialize pause state tracking
        m_lastPauseState = ENGINE::Engine::IsPaused();
    }

    void PauseButtonScript::OnUpdate(float deltaTime)
    {
        // Update button text based on pause state
        bool currentPauseState = ENGINE::Engine::IsPaused();
        
        // Only update text if pause state changed
        if (currentPauseState != m_lastPauseState)
        {
            m_lastPauseState = currentPauseState;
            
            if (currentPauseState)
            {
                SetButtonText("Paused");
            }
            else
            {
                SetButtonText("Pause");
            }
        }
    }

    void PauseButtonScript::OnClick()
    {
        std::cout << "Pause button clicked" << std::endl;
        bool currentState = ENGINE::Engine::IsPaused();
        ENGINE::Engine::SetPaused(!currentState);
    }
}

// Auto-register this script (must be at global scope, outside namespace)
REGISTER_USER_SCRIPT(ENGINE::PauseButtonScript, "PauseButtonScript", PauseButtonScript)
