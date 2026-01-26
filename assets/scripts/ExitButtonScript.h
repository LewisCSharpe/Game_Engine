#pragma once

#include "UserScriptInterface.h"

namespace ENGINE
{
    class ExitButtonScript : public Script
    {
    public:
        ExitButtonScript() = default;
        virtual ~ExitButtonScript() = default;

        virtual void OnClick() override;
    };
}
