#include "PointLightComponent.h"
#include "GameObject.h"

namespace ENGINE
{
    PointLightComponent::PointLightComponent()
        : m_color(1.0f, 1.0f, 1.0f)
        , m_diffuseAmount(1.0f)
        , m_specularAmount(1.0f)
        , m_intensity(1.0f)
        , m_range(10.0f)
    {
    }

    PointLightComponent::PointLightComponent(const glm::vec3& color, float diffuseAmount, float specularAmount, float intensity)
        : m_color(color)
        , m_diffuseAmount(diffuseAmount)
        , m_specularAmount(specularAmount)
        , m_intensity(intensity)
        , m_range(10.0f)
    {
    }

    glm::vec3 PointLightComponent::GetPosition() const
    {
        auto parent = GetParent().lock();
        if (parent)
        {
            // Cast to GameObject since GetComponent is only available on GameObject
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
