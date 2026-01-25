#include "LightingSystem.h"
#include "PointLightComponent.h"
#include "TransformComponent.h"

namespace ENGINE
{
    LightingSystem::LightingSystem()
    {
        m_lights.reserve(8); // max lights for shadow casting
    }

    void LightingSystem::Update(const std::vector<GameObjectPtr>& gameObjects)
    {
        m_lights.clear();

        // collect all PointLight components from GameObjects
        for (const auto& gameObject : gameObjects)
        {
            if (!gameObject || !gameObject->IsAlive())
                continue;

            auto pointLight = gameObject->GetComponent<PointLightComponent>();
            if (!pointLight)
                continue;

            // Get world position from TransformComponent
            auto transform = gameObject->GetComponent<TransformComponent>();
            if (!transform)
                continue;

            // create light data struct
            LightData light;
            light.position = transform->GetWorldPosition();
            light.diffuse = pointLight->GetColor() * pointLight->GetDiffuseAmount();
            light.specular = pointLight->GetColor() * pointLight->GetSpecularAmount();
            light.intensity = pointLight->GetIntensity();
            light.range = pointLight->GetRange();

            m_lights.push_back(light);

            // Limit to 32 lights for lighting
            if (m_lights.size() >= 32)
                break;
        }
    }
}
