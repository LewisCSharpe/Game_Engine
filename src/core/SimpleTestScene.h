#pragma once

#include "Scene.h"
#include "GameObject.h"
#include "TransformComponent.h"
#include "RenderComponent.h"
#include "CameraComponent.h"
#include "ShaderUniformComponent.h"
#include "PostProcessingSystem.h"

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

    private:
        void CreateCamera();
        void CreateLavaCube();
        void CreateCuruthersModel();
    };
}