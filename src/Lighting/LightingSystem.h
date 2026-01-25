#pragma once

#include "Core.h"
#include "PointLightComponent.h"
#include "GameObject.h"
#include <glm/glm.hpp>
#include <vector>

namespace ENGINE
{
    /**
     * @brief Light data structure matching the shader Light struct
     */
    struct LightData
    {
        glm::vec3 position;
        glm::vec3 diffuse;
        glm::vec3 specular;
        float intensity;
        float range;  // Light range/falloff distance
    };

    /**
     * @brief Lighting system that collects and manages point lights
     */
    class LightingSystem
    {
    public:
        LightingSystem();
        ~LightingSystem() = default;

        /**
         * @brief Update lights from scene GameObjects
         * Should be called before rendering each frame
         */
        void Update(const std::vector<GameObjectPtr>& gameObjects);

        /**
         * @brief Get all lights (for use by RenderSystem)
         */
        const std::vector<LightData>& GetLights() const { return m_lights; }

        /**
         * @brief Get number of active lights
         */
        size_t GetLightCount() const { return m_lights.size(); }

    private:
        std::vector<LightData> m_lights;
    };
}
