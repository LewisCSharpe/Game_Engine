#pragma once

#include "Component.h"
#include "TransformComponent.h"
#include <glm/glm.hpp>

namespace ENGINE
{
    /**
     * @brief Point light component for lighting GameObjects
     * Position is derived from the parent GameObject's TransformComponent
     */
    class PointLightComponent : public Component
    {
    public:
        PointLightComponent();
        PointLightComponent(const glm::vec3& color, float diffuseAmount = 1.0f, float specularAmount = 1.0f, float intensity = 1.0f);

        // Getters
        glm::vec3 GetColor() const { return m_color; }
        float GetDiffuseAmount() const { return m_diffuseAmount; }
        float GetSpecularAmount() const { return m_specularAmount; }
        float GetIntensity() const { return m_intensity; }
        float GetRange() const { return m_range; }
        glm::vec3 GetPosition() const;  // Gets world position from TransformComponent

        // Setters
        void SetColor(const glm::vec3& color) { m_color = color; }
        void SetDiffuseAmount(float diffuseAmount) { m_diffuseAmount = diffuseAmount; }
        void SetSpecularAmount(float specularAmount) { m_specularAmount = specularAmount; }
        void SetIntensity(float intensity) { m_intensity = intensity; }
        void SetRange(float range) { m_range = (range < 0.1f) ? 0.1f : range; }  // Clamp to minimum 0.1

    private:
        glm::vec3 m_color = glm::vec3(1.0f, 1.0f, 1.0f);  // White by default
        float m_diffuseAmount = 1.0f;
        float m_specularAmount = 1.0f;
        float m_intensity = 1.0f;
        float m_range = 10.0f;  // Light range/falloff distance (default 10 units)
    };
}
