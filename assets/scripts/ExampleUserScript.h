#pragma once

#include "UserScriptInterface.h"

namespace ENGINE
{
    class ExampleUserScript : public Script
    {
    public:
        ExampleUserScript();
        virtual ~ExampleUserScript() = default;

        virtual void OnStart() override;
        virtual void OnUpdate(float deltaTime) override;

        void SetSpeed(float speed) { m_speed = speed; }
        float GetSpeed() const { return m_speed; }

    private:
        float m_speed = 5.0f; 
    };
}
