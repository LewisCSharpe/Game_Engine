#pragma once

// Include the user script interface - this provides access to ENGINE::Script and ENGINE::Engine
#include "UserScriptInterface.h"

namespace ENGINE
{
    /**
     * @brief Script for exit button that returns to editor
     */
    class ExitButtonScript : public Script
    {
    public:
        ExitButtonScript() = default;
        virtual ~ExitButtonScript() = default;

        virtual void OnClick() override;
    };
}
