#include "AudioListenerComponent.h"
#include "GameObject.h"

namespace ENGINE
{
    glm::vec3 AudioListenerComponent::GetPosition() const
    {
        auto parent = GetParent().lock();
        if (parent)
        {
            auto gameObject = std::dynamic_pointer_cast<GameObject>(parent);
            if (gameObject)
            {
                auto transform = gameObject->GetComponent<TransformComponent>();
                if (transform)
                {
                    return transform->GetWorldPosition();
                }
            }
        }
        return glm::vec3(0.0f);
    }
}
