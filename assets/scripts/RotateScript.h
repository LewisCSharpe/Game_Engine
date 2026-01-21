#pragma once

// RotateScript - Rotates a GameObject around the Y axis
// This script is compiled as a DLL and loaded dynamically by the engine

#include "UserScriptInterface.h"

namespace ENGINE
{
    /**
     * @brief Script that rotates a GameObject's TransformComponent
     * Rotates around the Y axis at a constant speed
     */
    class RotateScript : public Script
    {
    public:
        RotateScript();
        virtual ~RotateScript() = default;

        virtual void OnStart() override;
        virtual void OnUpdate(float deltaTime) override;

        // Rotation speed in degrees per second
        void SetRotationSpeed(float speed) { m_rotationSpeed = speed; }
        float GetRotationSpeed() const { return m_rotationSpeed; }

    private:
        float m_rotationSpeed = 90.0f; // degrees per second
    };
}
