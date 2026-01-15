#pragma once

#include <memory>

namespace ENGINE
{
    /**
     * @brief Base class for GameObject and UIObject
     * Allows Component to work with both types
     * Note: enable_shared_from_this is on GameObject/UIObject, not here
     */
    class Entity
    {
    public:
        Entity() = default;
        virtual ~Entity() = default;

        // Virtual methods that both GameObject and UIObject implement
        virtual void Start() = 0;
        virtual void Update(float deltaTime) = 0;
        virtual void Draw() = 0;
        virtual void OnDestroy() = 0;
        virtual void Kill() = 0;
        virtual bool IsAlive() const = 0;
    };
}
