#include "BoxColliderComponent.h"
#include "GameObject.h"
#include <algorithm>

namespace ENGINE
{
    BoxColliderComponent::BoxColliderComponent()
        : m_centerOffset(0.0f, 0.0f, 0.0f)
        , m_halfExtents(0.5f, 0.5f, 0.5f)
        , m_isTrigger(false)
    {
    }

    BoxColliderComponent::BoxColliderComponent(const glm::vec3& centerOffset, const glm::vec3& halfExtents)
        : m_centerOffset(centerOffset)
        , m_halfExtents(halfExtents)
        , m_isTrigger(false)
    {
        // Ensure half-extents are positive
        m_halfExtents.x = std::max(0.001f, m_halfExtents.x);
        m_halfExtents.y = std::max(0.001f, m_halfExtents.y);
        m_halfExtents.z = std::max(0.001f, m_halfExtents.z);
    }

    void BoxColliderComponent::SetHalfExtents(const glm::vec3& halfExtents)
    {
        // Ensure half-extents are positive
        m_halfExtents.x = std::max(0.001f, halfExtents.x);
        m_halfExtents.y = std::max(0.001f, halfExtents.y);
        m_halfExtents.z = std::max(0.001f, halfExtents.z);
    }

    std::shared_ptr<TransformComponent> BoxColliderComponent::GetTransform() const
    {
        auto parent = GetParent().lock();
        if (parent)
        {
            if (auto gameObject = std::dynamic_pointer_cast<GameObject>(parent))
            {
                return gameObject->GetComponent<TransformComponent>();
            }
        }
        return nullptr;
    }

    glm::vec3 BoxColliderComponent::GetWorldCenter() const
    {
        auto transform = GetTransform();
        if (!transform)
        {
            return m_centerOffset;
        }

        // Get world position
        glm::vec3 worldPos = transform->GetPosition();
        
        // Apply rotation to center offset
        glm::mat4 rotationMatrix = transform->GetRotationMatrix();
        glm::vec3 rotatedOffset = glm::vec3(rotationMatrix * glm::vec4(m_centerOffset, 1.0f));
        
        return worldPos + rotatedOffset;
    }

    void BoxColliderComponent::GetWorldAxes(glm::vec3& axisX, glm::vec3& axisY, glm::vec3& axisZ) const
    {
        auto transform = GetTransform();
        if (!transform)
        {
            // Default axes if no transform
            axisX = glm::vec3(1.0f, 0.0f, 0.0f);
            axisY = glm::vec3(0.0f, 1.0f, 0.0f);
            axisZ = glm::vec3(0.0f, 0.0f, 1.0f);
            return;
        }

        // Get rotation matrix and extract axes
        glm::mat4 rotationMatrix = transform->GetRotationMatrix();
        
        // Columns of rotation matrix are the rotated basis vectors
        axisX = glm::normalize(glm::vec3(rotationMatrix[0]));
        axisY = glm::normalize(glm::vec3(rotationMatrix[1]));
        axisZ = glm::normalize(glm::vec3(rotationMatrix[2]));
    }

    glm::vec3 BoxColliderComponent::GetWorldHalfExtents() const
    {
        auto transform = GetTransform();
        if (!transform)
        {
            return m_halfExtents;
        }

        // Scale half-extents by transform scale
        glm::vec3 scale = transform->GetScale();
        return glm::vec3(
            m_halfExtents.x * scale.x,
            m_halfExtents.y * scale.y,
            m_halfExtents.z * scale.z
        );
    }

    void BoxColliderComponent::GetWorldCorners(glm::vec3 corners[8]) const
    {
        glm::vec3 center = GetWorldCenter();
        glm::vec3 worldHalfExtents = GetWorldHalfExtents();
        
        glm::vec3 axisX, axisY, axisZ;
        GetWorldAxes(axisX, axisY, axisZ);
        
        // Calculate corner offsets in world space
        glm::vec3 offsets[8] = {
            -axisX * worldHalfExtents.x - axisY * worldHalfExtents.y - axisZ * worldHalfExtents.z,
            +axisX * worldHalfExtents.x - axisY * worldHalfExtents.y - axisZ * worldHalfExtents.z,
            +axisX * worldHalfExtents.x + axisY * worldHalfExtents.y - axisZ * worldHalfExtents.z,
            -axisX * worldHalfExtents.x + axisY * worldHalfExtents.y - axisZ * worldHalfExtents.z,
            -axisX * worldHalfExtents.x - axisY * worldHalfExtents.y + axisZ * worldHalfExtents.z,
            +axisX * worldHalfExtents.x - axisY * worldHalfExtents.y + axisZ * worldHalfExtents.z,
            +axisX * worldHalfExtents.x + axisY * worldHalfExtents.y + axisZ * worldHalfExtents.z,
            -axisX * worldHalfExtents.x + axisY * worldHalfExtents.y + axisZ * worldHalfExtents.z
        };
        
        // Add center to each offset
        for (int i = 0; i < 8; ++i)
        {
            corners[i] = center + offsets[i];
        }
    }
}
