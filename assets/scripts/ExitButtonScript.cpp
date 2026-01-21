// Exit button script implementation
// Returns to editor when clicked

#include "ExitButtonScript.h"
#include "UserScriptInterface.h"
#include <iostream>

namespace ENGINE
{
    void ExitButtonScript::OnClick()
    {
        std::cout << "Exit button clicked - returning to editor" << std::endl;
        ENGINE::Engine::RequestReturnToEditor();
    }
}

// Auto-register this script (must be at global scope, outside namespace)
REGISTER_USER_SCRIPT(ENGINE::ExitButtonScript, "ExitButtonScript", ExitButtonScript)
