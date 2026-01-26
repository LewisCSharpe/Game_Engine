#pragma once

#include "Component.h"
#include "TransformComponent.h"
#include <glm/glm.hpp>

namespace ENGINE
{
    /**
     * @brief Audio listener component for 3D audio positioning
     * Attach to player GameObject to hear proximity based audio
     */
    class AudioListenerComponent : public Component
    {
    public:
        AudioListenerComponent() = default;
        virtual ~AudioListenerComponent() = default;

        /**
         * @brief Get world position from TransformComponent
         */
        glm::vec3 GetPosition() const;
    };
}
