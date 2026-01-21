#pragma once

#include <memory>

namespace ENGINE
{
    // Forward declaration
    class GameObject;

    /**
     * @brief Base class for all scripts that can be attached to GameObjects
     * Scripts provide custom behavior for GameObjects through lifecycle methods
     */
    class Script
    {
    public:
        Script() = default;
        virtual ~Script() = default;

        // Lifecycle methods - called by ScriptComponent
        virtual void OnStart() {}
        virtual void OnUpdate(float deltaTime) {}
        virtual void OnDestroy() {}

        // Set the GameObject this script is attached to
        void SetGameObject(std::shared_ptr<GameObject> gameObject) { m_gameObject = gameObject; }
        std::shared_ptr<GameObject> GetGameObject() const { return m_gameObject.lock(); }

    protected:
        std::weak_ptr<GameObject> m_gameObject;
    };
}
