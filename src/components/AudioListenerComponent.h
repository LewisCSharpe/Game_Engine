#pragma once

#include "Component.h"
#include "TransformComponent.h"
#include <glm/glm.hpp>

namespace ENGINE
{
    /**
     * @brief Audio listener component for 3D audio positioning
     * Similar to Unity's AudioListener component
     * Attach to player GameObject to hear proximity-based audio
     */
    class AudioListenerComponent : public Component
    {
    public:
        AudioListenerComponent() = default;
        virtual ~AudioListenerComponent() = default;

        // Get world position from TransformComponent
        glm::vec3 GetPosition() const;
    };
}
