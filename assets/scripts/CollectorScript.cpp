// CollectorScript implementation
// Picks up collectables on collision/trigger and updates ScoreText UI

#include "CollectorScript.h"
#include "UserScriptInterface.h"
#include "EngineAPI.h"
#include "GameObject.h"
#include "UIObject.h"
#include "UITextComponent.h"
#include "AudioSourceComponent.h"
#include <string>

namespace ENGINE
{
    CollectorScript::CollectorScript()
        : m_score(0)
    {
    }

    void CollectorScript::OnStart()
    {
        m_score = 0;
        UpdateScoreText();
    }

    void CollectorScript::OnUpdate(float deltaTime)
    {
        (void)deltaTime;
    }

    void CollectorScript::OnCollisionEnter(std::shared_ptr<GameObject> other)
    {
        if (!other || !other->IsAlive())
        {
            return;
        }
        if (other->GetTag() == "Collectable")
        {
            Collect(other);
        }
    }

    void CollectorScript::OnTriggerEnter(std::shared_ptr<GameObject> other)
    {
        if (!other || !other->IsAlive())
        {
            return;
        }
        if (other->GetTag() == "Collectable")
        {
            Collect(other);
        }
    }

    void CollectorScript::Collect(std::shared_ptr<GameObject> collectable)
    {
        m_score++;
        collectable->Kill();
        UpdateScoreText();
        auto gameObject = GetGameObject();
        auto audioSource = gameObject->GetComponent<AudioSourceComponent>();
        if (audioSource)
        {
            // Just call Play() - AudioSystem will handle restarting if already playing
            API::PlayAudio(audioSource);
            std::cout << "CollectorScript: Playing audio on collection" << std::endl;
        }
    }

    void CollectorScript::UpdateScoreText()
    {
        auto scoreUI = API::GetUIObjectByName(s_scoreTextName);
        if (!scoreUI)
        {
            return;
        }
        auto textComp = scoreUI->GetComponent<UITextComponent>();
        if (!textComp)
        {
            return;
        }
        std::string label = "artefacts: " + std::to_string(m_score);
        API::SetTextComponentText(textComp, label);
    }
}

REGISTER_USER_SCRIPT(ENGINE::CollectorScript, "CollectorScript", CollectorScript)
