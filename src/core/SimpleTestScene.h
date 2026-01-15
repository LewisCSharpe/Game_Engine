#pragma once

#include "Scene.h"
#include "GameObject.h"
#include "UIObject.h"
#include "TransformComponent.h"
#include "RenderComponent.h"
#include "CameraComponent.h"
#include "ShaderUniformComponent.h"
#include "PostProcessingSystem.h"
#include "UITransformComponent.h"
#include "UIButtonComponent.h"
#include <memory>

namespace ENGINE
{
    /**
     * @brief Simple test scene demonstrating the scene system
     */
    class SimpleTestScene : public Scene
    {
    public:
        SimpleTestScene(CoreWeakPtr core);
        virtual ~SimpleTestScene() = default;

        virtual void Setup() override;
        virtual void Update(float deltaTime) override;
        virtual void UpdateUI(float deltaTime) override;
        virtual void Reset() override;  // Reset scene-specific state (like rotation)

    private:
        void CreateCamera();
        void CreateLavaCube();
        void CreateCuruthersModel();
        void CreateUIButtons();

        UIObjectPtr m_pauseButtonObject;
        UIObjectPtr m_exitButtonObject;
        
        // Scene state that needs to be reset between runs
        float m_rotation = 0.0f;  // Rotation state for animation
    };
}