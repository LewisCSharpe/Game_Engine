// CollisionTestScript implementation
// This script is compiled as a DLL and loaded dynamically by the engine

#include "CollisionTestScript.h"
#include "UserScriptInterface.h"
#include "GameObject.h"
#include "AudioSourceComponent.h"
#include <iostream>

namespace ENGINE
{
    CollisionTestScript::CollisionTestScript()
    {
    }

    void CollisionTestScript::OnStart()
    {
        // Script started - can initialize here if needed
        auto gameObject = GetGameObject();
        if (gameObject)
        {
            std::cout << "CollisionTestScript: Started on GameObject '" << gameObject->GetName() << "'" << std::endl;
        }
    }

    void CollisionTestScript::OnCollisionEnter(std::shared_ptr<GameObject> other)
    {
        if (!other)
        {
            return;
        }

        auto gameObject = GetGameObject();
        std::string thisName = gameObject ? gameObject->GetName() : "Unknown";
        std::string otherName = other->GetName();
        
        std::cout << "object hit" << std::endl;
        std::cout << "CollisionTestScript: '" << thisName << "' collided with '" << otherName << "'" << std::endl;

        // Play audio if AudioSourceComponent is attached to this GameObject
        if (gameObject)
        {
            auto audioSource = gameObject->GetComponent<AudioSourceComponent>();
            if (audioSource)
            {
                Engine::PlayAudio(audioSource);
                std::cout << "CollisionTestScript: Playing audio on collision" << std::endl;
            }
        }
    }

    void CollisionTestScript::OnTriggerEnter(std::shared_ptr<GameObject> other)
    {
        auto gameObject = GetGameObject();
        std::string thisName = gameObject ? gameObject->GetName() : "Unknown";
        std::string otherName = other->GetName();

        std::cout << "triggr hit" << std::endl;
        std::cout << "CollisionTestScript: '" << thisName << "' trigger with '" << otherName << "'" << std::endl;
    }
}

// Auto-register this script (must be at global scope, outside namespace)
REGISTER_USER_SCRIPT(ENGINE::CollisionTestScript, "CollisionTestScript", CollisionTestScript)
