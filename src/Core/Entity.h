#pragma once

#include <memory>

namespace ENGINE
{
    /**
     * @brief Base class for GameObject and UIObject
     * Allows Component to work with both types
     */
    class Entity
    {
    public:
        Entity() = default;
        virtual ~Entity() = default;

        /**
         * @brief Start entity lifecycle
         */
        virtual void Start() = 0;
        /**
         * @brief Update entity
         */
        virtual void Update(float deltaTime) = 0;
        /**
         * @brief Draw entity
         */
        virtual void Draw() = 0;
        /**
         * @brief Cleanup entity
         */
        virtual void OnDestroy() = 0;
        /**
         * @brief Mark entity as dead
         */
        virtual void Kill() = 0;
        /**
         * @brief Check if entity is alive
         */
        virtual bool IsAlive() const = 0;
    };
}
