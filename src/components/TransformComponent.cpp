#include "TransformComponent.h"
#include "GameObject.h"

namespace ENGINE
{
    std::shared_ptr<TransformComponent> TransformComponent::GetHierarchyParentTransform() const
    {
        auto ownerEntity = GetParent().lock();
        if (!ownerEntity) return nullptr;

        auto ownerGameObject = std::dynamic_pointer_cast<GameObject>(ownerEntity);
        if (!ownerGameObject) return nullptr;

        auto hierarchyParent = ownerGameObject->GetParent();
        if (!hierarchyParent) return nullptr;

        return hierarchyParent->GetComponent<TransformComponent>();
    }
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
        // Apply rotations in order: Yaw (Y), Pitch (X), Roll (Z) for local space behavior
        glm::mat4 rotation = glm::mat4(1.0f);
        rotation = glm::rotate(rotation, glm::radians(m_rotation.y), glm::vec3(0, 1, 0));  // Yaw
        rotation = glm::rotate(rotation, glm::radians(m_rotation.x), glm::vec3(1, 0, 0));  // Pitch
        rotation = glm::rotate(rotation, glm::radians(m_rotation.z), glm::vec3(0, 0, 1));  // Roll
        return rotation;
    }

    glm::mat4 TransformComponent::GetLocalModelMatrix() const
    {
        glm::mat4 model = glm::mat4(1.0f);
        model = glm::translate(model, m_position);
        model = model * GetRotationMatrix();
        model = glm::scale(model, m_scale);
        return model;
    }

    glm::mat4 TransformComponent::GetModelMatrix() const
    {
        glm::mat4 localMatrix = GetLocalModelMatrix();
        
        if (auto parentTransform = GetHierarchyParentTransform())
        {
            return parentTransform->GetModelMatrix() * localMatrix;
        }
        
        return localMatrix;  // No parent, local is world
    }

    glm::vec3 TransformComponent::GetWorldPosition() const
    {
        glm::mat4 worldMatrix = GetModelMatrix();
        return glm::vec3(worldMatrix[3]);  // Extract translation from matrix
    }

    glm::vec3 TransformComponent::GetWorldRotation() const
    {
        // Extract rotation from world matrix by removing scale
        glm::mat4 worldMatrix = GetModelMatrix();
        glm::vec3 col0 = glm::vec3(worldMatrix[0]);
        glm::vec3 col1 = glm::vec3(worldMatrix[1]);
        glm::vec3 col2 = glm::vec3(worldMatrix[2]);
        
        // Normalize columns to remove scale
        glm::vec3 scale = glm::vec3(glm::length(col0), glm::length(col1), glm::length(col2));
        if (scale.x > 0.0001f) col0 /= scale.x;
        if (scale.y > 0.0001f) col1 /= scale.y;
        if (scale.z > 0.0001f) col2 /= scale.z;
        
        // Convert rotation matrix to Euler angles
        glm::mat3 rotMat = glm::mat3(col0, col1, col2);
        float sy = sqrt(rotMat[0][0] * rotMat[0][0] + rotMat[1][0] * rotMat[1][0]);
        bool singular = sy < 1e-6;
        
        float x = singular ? atan2(-rotMat[1][2], rotMat[1][1]) : atan2(rotMat[2][1], rotMat[2][2]);
        float y = atan2(-rotMat[2][0], sy);
        float z = singular ? 0.0f : atan2(rotMat[1][0], rotMat[0][0]);
        
        return glm::degrees(glm::vec3(x, y, z));
    }

    glm::vec3 TransformComponent::GetWorldScale() const
    {
        glm::mat4 worldMatrix = GetModelMatrix();
        return glm::vec3(
            glm::length(glm::vec3(worldMatrix[0])),
            glm::length(glm::vec3(worldMatrix[1])),
            glm::length(glm::vec3(worldMatrix[2]))
        );
    }

    void TransformComponent::SetWorldPosition(const glm::vec3& worldPosition)
    {
        if (auto parentTransform = GetHierarchyParentTransform())
        {
            glm::mat4 parentInverse = glm::inverse(parentTransform->GetModelMatrix());
            m_position = glm::vec3(parentInverse * glm::vec4(worldPosition, 1.0f));
        }
        else
        {
            m_position = worldPosition;
        }
    }

    void TransformComponent::SetWorldRotation(const glm::vec3& worldRotation)
    {
        if (auto parentTransform = GetHierarchyParentTransform())
        {
            m_rotation = worldRotation - parentTransform->GetWorldRotation();
        }
        else
        {
            m_rotation = worldRotation;
        }
    }

    void TransformComponent::SetWorldScale(const glm::vec3& worldScale)
    {
        if (auto parentTransform = GetHierarchyParentTransform())
        {
            glm::vec3 parentWorldScale = parentTransform->GetWorldScale();
            if (parentWorldScale.x != 0.0f && parentWorldScale.y != 0.0f && parentWorldScale.z != 0.0f)
            {
                SetScale(worldScale / parentWorldScale);
            }
            else
            {
                SetScale(worldScale);
            }
        }
        else
        {
            SetScale(worldScale);
        }
    }

    glm::vec3 TransformComponent::GetForward() const
    {
        glm::mat4 rotation = GetRotationMatrix();
        return glm::normalize(-glm::vec3(rotation[2]));  // -Z for forward
    }

    glm::vec3 TransformComponent::GetRight() const
    {
        return glm::normalize(glm::vec3(GetRotationMatrix()[0]));  // X axis
    }

    glm::vec3 TransformComponent::GetUp() const
    {
        return glm::normalize(glm::vec3(GetRotationMatrix()[1]));  // Y axis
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