#include "TransformComponent.h"

namespace ENGINE
{
    TransformComponent::TransformComponent() = default;

    TransformComponent::TransformComponent(const glm::vec3& position)
        : m_position(position)
    {
    }

    TransformComponent::TransformComponent(const glm::vec3& position, const glm::vec3& rotation, const glm::vec3& scale)
        : m_position(position), m_rotation(rotation), m_scale(scale)
    {
    }

    glm::mat4 TransformComponent::GetRotationMatrix() const
    {
        // Build rotation matrix only (no translation or scale)
        // For local space rotation, apply rotations in order: Yaw (Y), Pitch (X), Roll (Z)
        // When applying rotations sequentially with glm::rotate, each rotation is applied
        // in the coordinate space already transformed by previous rotations, giving local space behavior
        glm::mat4 rotation = glm::mat4(1.0f);
        
        // Apply rotations in order for proper local space rotation
        // Yaw first (around Y axis - initially world Y, becomes local Y)
        rotation = glm::rotate(rotation, glm::radians(m_rotation.y), glm::vec3(0, 1, 0));  // Yaw around Y
        // Pitch second (around X axis - now the rotated X from yaw, so local X)
        rotation = glm::rotate(rotation, glm::radians(m_rotation.x), glm::vec3(1, 0, 0));  // Pitch around local X
        // Roll third (around Z axis - now the rotated Z from yaw and pitch, so local Z)
        rotation = glm::rotate(rotation, glm::radians(m_rotation.z), glm::vec3(0, 0, 1));  // Roll around local Z
        
        return rotation;
    }

    glm::mat4 TransformComponent::GetModelMatrix() const
    {
        // Build model matrix with local space rotation
        glm::mat4 model = glm::mat4(1.0f);
        
        // Apply translation
        model = glm::translate(model, m_position);
        
        // Apply rotation matrix
        model = model * GetRotationMatrix();
        
        // Apply scale
        model = glm::scale(model, m_scale);
        
        return model;
    }

    glm::vec3 TransformComponent::GetForward() const
    {
        // Extract forward vector from rotation matrix
        // In a rotation matrix, columns represent the rotated basis vectors
        // Column 0 = right (X), Column 1 = up (Y), Column 2 = forward (Z in local space)
        // In OpenGL camera convention, forward is typically -Z in world space
        glm::mat4 rotation = GetRotationMatrix();
        // Extract third column (Z axis in local space)
        // rotation[2] gives column 2 as vec4, we take first 3 components as vec3
        glm::vec3 forward = glm::vec3(rotation[2]);
        return glm::normalize(-forward);  // Negate for forward direction (camera looks down -Z)
    }

    glm::vec3 TransformComponent::GetRight() const
    {
        // Extract right vector from rotation matrix
        // Right is the first column (X axis) of the rotation matrix
        glm::mat4 rotation = GetRotationMatrix();
        // rotation[0] gives column 0 as vec4, we take first 3 components as vec3
        return glm::normalize(glm::vec3(rotation[0]));
    }

    glm::vec3 TransformComponent::GetUp() const
    {
        // Extract up vector from rotation matrix
        // Up is the second column (Y axis) of the rotation matrix
        glm::mat4 rotation = GetRotationMatrix();
        // rotation[1] gives column 1 as vec4, we take first 3 components as vec3
        return glm::normalize(glm::vec3(rotation[1]));
    }

    void TransformComponent::SetScale(const glm::vec3& scale)
    {
        // Validate and clamp scale values to prevent zero or negative values
        const float minScale = 0.001f;
        m_scale.x = (scale.x < minScale) ? minScale : scale.x;
        m_scale.y = (scale.y < minScale) ? minScale : scale.y;
        m_scale.z = (scale.z < minScale) ? minScale : scale.z;
    }

    void TransformComponent::SetScale(float scale)
    {
        // Validate and clamp scale value
        const float minScale = 0.001f;
        float clampedScale = (scale < minScale) ? minScale : scale;
        m_scale = glm::vec3(clampedScale);
    }
}