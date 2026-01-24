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
        m_controlMode(ROTATION),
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
        UpdateProjection();
    }

    CameraComponent::CameraComponent(CameraType type, float fov, float nearPlane, float farPlane)
        : m_type(type),
        m_controlMode(ROTATION), 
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
        UpdateVectors();
        
        // automatically add rendercmponent with camera arrow for editor visualization
        auto parent = GetParent().lock();
        if (parent)
        {
            auto gameObject = std::dynamic_pointer_cast<GameObject>(parent);
            if (gameObject)
            {
                auto existingRender = gameObject->GetComponent<RenderComponent>();
                
                // Add RenderComponent with camera arrow model, marked as editor-only
                auto renderComp = gameObject->AddComponent<RenderComponent>("models/engineObjects/cameraArrow.obj");
                if (renderComp)
                {
                    // does not rnder in the game window, only visible in editor
                    renderComp->SetEditorOnly(true);
                    renderComp->SetModel("models/engineObjects/cameraArrow.obj");
                    // Plain white texture
                    renderComp->SetColor(glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));
                }
            }
        }
    }

    void CameraComponent::OnUpdate(float deltaTime)
    {
        UpdateVectors();
    }

    glm::mat4 CameraComponent::GetViewMatrix() const
    {
        glm::vec3 position = GetPosition();
        
        if (m_controlMode == ROTATION)
        {
            // Rotation based camera uses object transform to aim camera
            auto parent = GetParent().lock();
            if (parent)
            {
                auto gameObject = std::dynamic_pointer_cast<GameObject>(parent);
                if (gameObject)
                {
                    auto transform = gameObject->GetComponent<TransformComponent>();
                    if (transform)
                    {
                        // Get direction vectors directly from transform
                        glm::vec3 forward = transform->GetForward();
                        glm::vec3 up = transform->GetUp();
                        
                        glm::vec3 target = position + forward;
                        
                        // Use the transforms up vector accounting for roll
                        if (glm::length(up) > 0.001f)
                        {
                            return glm::lookAt(position, target, up);
                        }
                        else
                        {
                            return glm::lookAt(position, target, m_upVector);
                        }
                    }
                }
            }
        }
        else
        {
            // LOOK_AT mode: camera is directed at point in space regardles of objects tranform
            return glm::lookAt(position, m_lookAt, m_upVector);
        }
    }

    glm::vec3 CameraComponent::GetPosition() const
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
                    return transform->GetPosition();
                }
            }
        }
    }

    void CameraComponent::Move(const glm::vec3& movement)
    {
        // move by modifying parent gameObject TransformComponent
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
            auto parent = GetParent().lock();
            if (parent)
            {
                auto gameObject = std::dynamic_pointer_cast<GameObject>(parent);
                if (gameObject)
                {
                    auto transform = gameObject->GetComponent<TransformComponent>();
                    if (transform)
                    {
                        transform->RotateYaw(yaw * m_lookSensitivity);  
                        transform->RotatePitch(pitch * m_lookSensitivity); 
                        
                        // constrain pitch to prevent gimbal lock
                        float currentPitch = transform->GetPitch();
                        if (currentPitch > 89.0f)
                        {
                            transform->SetPitch(89.0f);
                        }
                        else if (currentPitch < -89.0f)
                        {
                            transform->SetPitch(-89.0f);
                        }
                        
                        UpdateVectors();
                    }
                }
            }
        }
        else
        {
            // LOOK_AT mode
            m_yaw += yaw * m_lookSensitivity;
            m_pitch += pitch * m_lookSensitivity;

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
        glm::vec3 position = GetPosition();
        
        if (m_controlMode == ROTATION)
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
                        m_forward = transform->GetForward();
                        m_right = transform->GetRight();
                        m_up = transform->GetUp();
                        
                        glm::vec3 rotation = transform->GetRotation();
                        m_pitch = rotation.x;
                        m_yaw = rotation.y;
                    }
                }
            }
        }
        else
        {
            glm::vec3 direction = m_lookAt - position;
            float length = glm::length(direction);
            
            if (length > 0.001f)
            {
                m_forward = glm::normalize(direction);
                
                m_right = glm::normalize(glm::cross(m_forward, m_upVector));
                m_up = glm::normalize(glm::cross(m_right, m_forward));

                m_pitch = glm::degrees(asin(m_forward.y));
                m_yaw = glm::degrees(atan2(m_forward.z, m_forward.x)) - 90.0f;
            }
            else
            {
                m_forward = glm::vec3(0.0f, 0.0f, -1.0f);
                m_right = glm::normalize(glm::cross(m_forward, m_upVector));
                m_up = glm::normalize(glm::cross(m_right, m_forward));
            }
        }
    }
}