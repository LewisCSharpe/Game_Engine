#pragma once

#include "UserScriptInterface.h"

namespace ENGINE
{
    class CollectorScript : public Script
    {
    public:
        CollectorScript();
        virtual ~CollectorScript() = default;

        virtual void OnStart() override;
        virtual void OnCollisionEnter(std::shared_ptr<GameObject> other) override;
        virtual void OnTriggerEnter(std::shared_ptr<GameObject> other) override;

    private:
        void Collect(std::shared_ptr<GameObject> collectable);
        void UpdateScoreText();

        int m_score = 0;
        static constexpr const char* s_scoreTextName = "ScoreText";
    };
}
