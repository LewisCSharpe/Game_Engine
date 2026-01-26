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

        if (gameObject)
        {
            auto audioSource = gameObject->GetComponent<AudioSourceComponent>();
            if (audioSource)
            {
                API::PlayAudio(audioSource);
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
REGISTER_USER_SCRIPT(ENGINE::CollisionTestScript, "CollisionTestScript", CollisionTestScript)
