#pragma once

#include "UserScriptInterface.h"

namespace ENGINE
{
    /**
     * @brief Collector script for picking up collectables
     *
     * Attach to the player's collect collision box (BoxCollider, optionally trigger).
     * When this collider hits an object with tag "Collectable", the collectable is
     * collected (score += 1), the collectable GameObject is destroyed, and the
     * UIObject named "ScoreText" (with UITextComponent) is updated.
     */
    class CollectorScript : public Script
    {
    public:
        CollectorScript();
        virtual ~CollectorScript() = default;

        virtual void OnStart() override;
        virtual void OnUpdate(float deltaTime) override;
        virtual void OnCollisionEnter(std::shared_ptr<GameObject> other) override;
        virtual void OnTriggerEnter(std::shared_ptr<GameObject> other) override;

    private:
        void Collect(std::shared_ptr<GameObject> collectable);
        void UpdateScoreText();

        int m_score = 0;
        static constexpr const char* s_scoreTextName = "ScoreText";
    };
}
