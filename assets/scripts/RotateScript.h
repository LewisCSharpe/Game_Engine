#pragma once

#include "UserScriptInterface.h"

namespace ENGINE
{
    class RotateScript : public Script
    {
    public:
        RotateScript();
        virtual ~RotateScript() = default;

        virtual void OnUpdate(float deltaTime) override;

        void SetRotationSpeed(float speed) { m_rotationSpeed = speed; }
        float GetRotationSpeed() const { return m_rotationSpeed; }

    private:
        float m_rotationSpeed;
    };
}
