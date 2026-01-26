#pragma once

#include "Component.h"
#include "TransformComponent.h"
#include <glm/glm.hpp>

namespace ENGINE
{
    /**
     * @brief Point light component for point lights within scene,
     * lights objects using Diffuse-Specular shader, 
     * and creates shadows using shadowmapping
     * Position derived from gameobject transform
     */
    class PointLightComponent : public Component
    {
    public:
        PointLightComponent();
        /**
         * @brief Construct point light with color and lighting parameters
         */
        PointLightComponent(const glm::vec3& color, float diffuseAmount = 1.0f, float specularAmount = 1.0f, float intensity = 1.0f);

        /**
         * @brief Get light color
         */
        glm::vec3 GetColor() const { return m_color; }
        /**
         * @brief Get diffuse amount
         */
        float GetDiffuseAmount() const { return m_diffuseAmount; }
        /**
         * @brief Get specular amount
         */
        float GetSpecularAmount() const { return m_specularAmount; }
        /**
         * @brief Get light intensity
         */
        float GetIntensity() const { return m_intensity; }
        /**
         * @brief Get light range
         */
        float GetRange() const { return m_range; }
        /**
         * @brief Get world position from TransformComponent
         */
        glm::vec3 GetPosition() const;

        /**
         * @brief Set light color
         */
        void SetColor(const glm::vec3& color) { m_color = color; }
        /**
         * @brief Set diffuse amount
         */
        void SetDiffuseAmount(float diffuseAmount) { m_diffuseAmount = diffuseAmount; }
        /**
         * @brief Set specular amount
         */
        void SetSpecularAmount(float specularAmount) { m_specularAmount = specularAmount; }
        /**
         * @brief Set light intensity
         */
        void SetIntensity(float intensity) { m_intensity = intensity; }
        /**
         * @brief Set light range
         */
        void SetRange(float range) { m_range = (range < 0.1f) ? 0.1f : range; }

    private:
        glm::vec3 m_color = glm::vec3(1.0f, 1.0f, 1.0f);  // White by default
        float m_diffuseAmount = 1.0f;
        float m_specularAmount = 1.0f;
        float m_intensity = 1.0f;
        float m_range = 10.0f;  // Light range/falloff distance 
    };
}
