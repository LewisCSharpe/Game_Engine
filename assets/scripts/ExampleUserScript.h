#pragma once

// Example user script header
// This demonstrates how to create a user script that will be compiled as a DLL

// Include the user script interface - this provides access to ENGINE::Script
// The engine will provide the correct include path during compilation
#include "UserScriptInterface.h"

namespace ENGINE
{
    /**
     * @brief Example user script that moves a GameObject forward
     * This script is compiled as a DLL and loaded dynamically by the engine
     */
    class ExampleUserScript : public Script
    {
    public:
        ExampleUserScript();
        virtual ~ExampleUserScript() = default;

        virtual void OnStart() override;
        virtual void OnUpdate(float deltaTime) override;

        // Custom properties
        void SetSpeed(float speed) { m_speed = speed; }
        float GetSpeed() const { return m_speed; }

    private:
        float m_speed = 5.0f; // units per second
    };
}
