#pragma once

#include "UserScriptInterface.h"

namespace ENGINE
{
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
