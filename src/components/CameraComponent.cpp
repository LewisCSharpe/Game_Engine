#include "CameraComponent.h"
#include "GameObject.h"
#include "RenderComponent.h"
#include "Core.h"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>

namespace ENGINE
{
    CameraComponent::CameraComponent()
        : m_type(STATIC),
        m_controlMode(ROTATION),  // Default to ROTATION mode for backwards compatibility
        m_lookAt(0.0f, 0.0f, 0.0f),
        m_upVector(0.0f, 1.0f, 0.0f),
        m_fov(45.0f),
        m_aspectRatio(16.0f / 9.0f),
        m_nearPlane(0.1f),
        m_farPlane(100.0f),
        m_yaw(-90.0f),
        m_pitch(0.0f),
        m_moveSpeed(5.0f),
        m_lookSensitivity(0.1f)
    {
        // Don't call UpdateVectors() in constructor - TransformComponent may not be set yet
        // UpdateVectors() will be called in OnStart() or OnUpdate()
        UpdateProjection();
    }

    CameraComponent::CameraComponent(CameraType type, float fov, float nearPlane, float farPlane)
        : m_type(type),
        m_controlMode(ROTATION),  // Default to ROTATION mode for backwards compatibility
        m_lookAt(0.0f, 0.0f, 0.0f),
        m_upVector(0.0f, 1.0f, 0.0f),
        m_fov(fov),
        m_aspectRatio(16.0f / 9.0f),
        m_nearPlane(nearPlane),
        m_farPlane(farPlane),
        m_yaw(-90.0f),
        m_pitch(0.0f),
        m_moveSpeed(5.0f),
        m_lookSensitivity(0.1f)
    {
        UpdateProjection();
    }

    void CameraComponent::OnStart()
    {
        // Initialize vectors once TransformComponent is available
        UpdateVectors();
        
        // Automatically add RenderComponent with camera arrow for editor visualization
        auto parent = GetParent().lock();
        if (parent)
        {
            auto gameObject = std::dynamic_pointer_cast<GameObject>(parent);
            if (gameObject)
            {
                // Check if RenderComponent with camera arrow already exists
                auto existingRender = gameObject->GetComponent<RenderComponent>();
                
                // Only add camera arrow if no RenderComponent exists, or if existing one is not the camera arrow
                if (!existingRender || existingRender->GetModelPath() != "models/engineObjects/cameraArrow.obj")
                {
                    // Add RenderComponent with camera arrow model, marked as editor-only
                    auto renderComp = gameObject->AddComponent<RenderComponent>("models/engineObjects/cameraArrow.obj");
                    if (renderComp)
                    {
                        renderComp->SetEditorOnly(true);
                        // Explicitly load the model immediately to ensure it's available for rendering
                        // This handles cases where OnStart() might not be called immediately
                        renderComp->SetModel("models/engineObjects/cameraArrow.obj");
                        // Set plain white texture by default
                        renderComp->SetColor(glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));
                    }
                }
                else
                {
                    // Ensure existing camera arrow RenderComponent is marked as editor-only
                    existingRender->SetEditorOnly(true);
                    // Ensure the model is loaded
                    if (!existingRender->GetModel())
                    {
                        existingRender->SetModel("models/engineObjects/cameraArrow.obj");
                    }
                    // Set plain white texture by default if not already set
                    if (existingRender->GetTexturePath().empty())
                    {
                        existingRender->SetColor(glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));
                    }
                }
            }
        }
    }

    void CameraComponent::OnUpdate(float deltaTime)
    {
        // Update vectors every frame to ensure they're current with TransformComponent position
        // Camera update logic would go here
        // For example, follow camera logic
        UpdateVectors();
    }

    glm::mat4 CameraComponent::GetViewMatrix() const
    {
        // Always get fresh position from TransformComponent (never cached)
        glm::vec3 position = GetPosition();
        
        if (m_controlMode == ROTATION)
        {
            // Rotation-based mode: Use TransformComponent rotation to determine orientation
            auto parent = GetParent().lock();
            if (parent)
            {
                auto gameObject = std::dynamic_pointer_cast<GameObject>(parent);
                if (gameObject)
                {
                    auto transform = gameObject->GetComponent<TransformComponent>();
                    if (transform)
                    {
                        glm::vec3 rotation = transform->GetRotation();
                        
                        // Calculate forward direction from Euler angles (in degrees)
                        // Invert yaw to match model matrix rotation direction (model rotates opposite to camera calculation)
                        float yawRad = glm::radians(-rotation.y);  // Negate yaw to match model matrix direction
                        float pitchRad = glm::radians(rotation.x);
                        
                        // Calculate forward vector from rotation
                        glm::vec3 forward;
                        forward.x = cos(yawRad) * cos(pitchRad);
                        forward.y = sin(pitchRad);
                        forward.z = sin(yawRad) * cos(pitchRad);
                        forward = glm::normalize(forward);
                        
                        // Calculate target point in front of camera
                        glm::vec3 target = position + forward;
                        
                        // Use world up vector (can be modified via SetUpVector)
                        return glm::lookAt(position, target, m_upVector);
                    }
                }
            }
            // Fallback if no TransformComponent
            return glm::lookAt(position, position + glm::vec3(0.0f, 0.0f, -1.0f), m_upVector);
        }
        else
        {
            // LOOK_AT mode: Use lookAt target position
            return glm::lookAt(position, m_lookAt, m_upVector);
        }
    }

    glm::vec3 CameraComponent::GetPosition() const
    {
        // Get position from parent GameObject's TransformComponent
        // Always query fresh - never cache the position
        auto parent = GetParent().lock();
        if (parent)
        {
            auto gameObject = std::dynamic_pointer_cast<GameObject>(parent);
            if (gameObject)
            {
                auto transform = gameObject->GetComponent<TransformComponent>();
                if (transform)
                {
                    // Return all three components (x, y, z) from TransformComponent
                    return transform->GetPosition();
                }
            }
        }
        // Fallback: return default position if no TransformComponent
        return glm::vec3(0.0f, 0.0f, 10.0f);
    }

    void CameraComponent::Move(const glm::vec3& movement)
    {
        // Move by modifying parent GameObject's TransformComponent
        auto parent = GetParent().lock();
        if (parent)
        {
            auto gameObject = std::dynamic_pointer_cast<GameObject>(parent);
            if (gameObject)
            {
                auto transform = gameObject->GetComponent<TransformComponent>();
                if (transform)
                {
                    transform->Move(movement);
                }
            }
        }
    }

    void CameraComponent::SetLookAt(const glm::vec3& lookAt)
    {
        m_lookAt = lookAt;
        UpdateVectors();
    }

    void CameraComponent::Rotate(float yaw, float pitch)
    {
        if (m_controlMode == ROTATION)
        {
            // ROTATION mode: Modify TransformComponent rotation directly
            auto parent = GetParent().lock();
            if (parent)
            {
                auto gameObject = std::dynamic_pointer_cast<GameObject>(parent);
                if (gameObject)
                {
                    auto transform = gameObject->GetComponent<TransformComponent>();
                    if (transform)
                    {
                        glm::vec3 rotation = transform->GetRotation();
                        
                        // Apply rotation changes (scaled by sensitivity)
                        rotation.y += yaw * m_lookSensitivity;  // Yaw rotates around Y axis
                        rotation.x += pitch * m_lookSensitivity;  // Pitch rotates around X axis
                        
                        // Constrain pitch to prevent gimbal lock
                        if (rotation.x > 89.0f) rotation.x = 89.0f;
                        if (rotation.x < -89.0f) rotation.x = -89.0f;
                        
                        // Update TransformComponent rotation
                        transform->SetRotation(rotation);
                        
                        // Update vectors to reflect the new rotation
                        UpdateVectors();
                    }
                }
            }
        }
        else
        {
            // LOOK_AT mode: Update internal yaw/pitch (for compatibility, but TransformComponent rotation takes precedence in ROTATION mode)
            m_yaw += yaw * m_lookSensitivity;
            m_pitch += pitch * m_lookSensitivity;

            // Constrain pitch
            if (m_pitch > 89.0f) m_pitch = 89.0f;
            if (m_pitch < -89.0f) m_pitch = -89.0f;

            UpdateVectors();
        }
    }

    void CameraComponent::UpdateProjection()
    {
        m_projectionMatrix = glm::perspective(
            glm::radians(m_fov),
            m_aspectRatio,
            m_nearPlane,
            m_farPlane
        );
    }

    void CameraComponent::UpdateVectors()
    {
        // Always get fresh position from TransformComponent (never use cached values)
        glm::vec3 position = GetPosition();
        
        if (m_controlMode == ROTATION)
        {
            // Rotation-based mode: Calculate forward from TransformComponent rotation
            auto parent = GetParent().lock();
            if (parent)
            {
                auto gameObject = std::dynamic_pointer_cast<GameObject>(parent);
                if (gameObject)
                {
                    auto transform = gameObject->GetComponent<TransformComponent>();
                    if (transform)
                    {
                        glm::vec3 rotation = transform->GetRotation();
                        
                        // Calculate forward direction from Euler angles (in degrees)
                        // Invert yaw to match model matrix rotation direction (model rotates opposite to camera calculation)
                        float yawRad = glm::radians(-rotation.y);  // Negate yaw to match model matrix direction
                        float pitchRad = glm::radians(rotation.x);
                        
                        // Calculate forward vector from rotation
                        m_forward.x = cos(yawRad) * cos(pitchRad);
                        m_forward.y = sin(pitchRad);
                        m_forward.z = sin(yawRad) * cos(pitchRad);
                        m_forward = glm::normalize(m_forward);
                        
                        // Re-calculate right and up vectors
                        m_right = glm::normalize(glm::cross(m_forward, m_upVector));
                        m_up = glm::normalize(glm::cross(m_right, m_forward));
                        
                        // Update internal yaw/pitch for compatibility
                        m_pitch = rotation.x;
                        m_yaw = rotation.y;
                    }
                }
                else
                {
                    // Fallback: use default forward
                    m_forward = glm::vec3(0.0f, 0.0f, -1.0f);
                    m_right = glm::normalize(glm::cross(m_forward, m_upVector));
                    m_up = glm::normalize(glm::cross(m_right, m_forward));
                }
            }
        }
        else
        {
            // LOOK_AT mode: Calculate forward from position to lookAt target
            glm::vec3 direction = m_lookAt - position;
            float length = glm::length(direction);
            
            if (length > 0.001f)
            {
                m_forward = glm::normalize(direction);
                
                // Re-calculate right and up vectors based on forward and upVector
                m_right = glm::normalize(glm::cross(m_forward, m_upVector));
                m_up = glm::normalize(glm::cross(m_right, m_forward));
                
                // Update yaw and pitch for compatibility with Rotate() method
                m_pitch = glm::degrees(asin(m_forward.y));
                m_yaw = glm::degrees(atan2(m_forward.z, m_forward.x)) - 90.0f;
            }
            else
            {
                // Position and lookAt are too close, use default forward
                m_forward = glm::vec3(0.0f, 0.0f, -1.0f);
                m_right = glm::normalize(glm::cross(m_forward, m_upVector));
                m_up = glm::normalize(glm::cross(m_right, m_forward));
            }
        }
    }
}