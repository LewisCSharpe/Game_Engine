#pragma once

// CollisionTestScript - Tests collision detection by outputting to console
// This script is compiled as a DLL and loaded dynamically by the engine

#include "UserScriptInterface.h"

namespace ENGINE
{
    /**
     * @brief Script that tests collision detection
     * Outputs "object hit" to console when OnCollisionEnter is called
     */
    class CollisionTestScript : public Script
    {
    public:
        CollisionTestScript();
        virtual ~CollisionTestScript() = default;

        virtual void OnStart() override;
        virtual void OnUpdate(float deltaTime) override {}
        
        // Physics collision callback
        virtual void OnCollisionEnter(std::shared_ptr<GameObject> other) override;
        virtual void OnCollisionExit(std::shared_ptr<GameObject> other) override {}

        virtual void OnTriggerEnter(std::shared_ptr<GameObject> other) override;
    };
}
