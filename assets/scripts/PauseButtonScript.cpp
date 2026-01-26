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
        m_lastPauseState = ENGINE::API::IsPaused();
    }

    void PauseButtonScript::OnUpdate(float deltaTime)
    {
        bool currentPauseState = ENGINE::API::IsPaused();
        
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
        bool currentState = ENGINE::API::IsPaused();
        ENGINE::API::SetPaused(!currentState);
    }
}

REGISTER_USER_SCRIPT(ENGINE::PauseButtonScript, "PauseButtonScript", PauseButtonScript)
