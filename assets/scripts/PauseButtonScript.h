#pragma once

// Include the user script interface - this provides access to ENGINE::Script and ENGINE::Engine
#include "UserScriptInterface.h"

namespace ENGINE
{
    /**
     * @brief Script for pause button that toggles game pause state
     * Updates button text to reflect current pause state
     */
    class PauseButtonScript : public Script
    {
    public:
        PauseButtonScript();
        virtual ~PauseButtonScript() = default;

        virtual void OnStart() override;
        virtual void OnUpdate(float deltaTime) override;
        virtual void OnClick() override;

    private:
        bool m_lastPauseState;
    };
}
