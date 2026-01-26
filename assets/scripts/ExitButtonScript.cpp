#include "ExitButtonScript.h"
#include "UserScriptInterface.h"
#include <iostream>

namespace ENGINE
{
    void ExitButtonScript::OnClick()
    {
        std::cout << "Exit button clicked - returning to editor" << std::endl;
        ENGINE::API::RequestReturnToEditor();
    }
}

REGISTER_USER_SCRIPT(ENGINE::ExitButtonScript, "ExitButtonScript", ExitButtonScript)
