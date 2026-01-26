#pragma once

#include "UserScriptInterface.h"

namespace ENGINE
{
    class CollisionTestScript : public Script
    {
    public:
        CollisionTestScript();
        virtual ~CollisionTestScript() = default;

        virtual void OnUpdate(float deltaTime) override {}
        
        // Physics collision callback
        virtual void OnCollisionEnter(std::shared_ptr<GameObject> other) override;
        virtual void OnCollisionExit(std::shared_ptr<GameObject> other) override {}

        virtual void OnTriggerEnter(std::shared_ptr<GameObject> other) override;
    };
}
