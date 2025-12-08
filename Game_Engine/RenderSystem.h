#pragma once

#include "System.h"
#include <memory>
#include <vector>
#include <glm/glm.hpp>

namespace ENGINE
{
    class Window;
    class TransformComponent;

    class RenderSystem : public System
    {
    public:
        RenderSystem(std::shared_ptr<Window> window);

        void Initialize() override;
        void Update(float deltaTime) override;
        void Render() override;
        void Shutdown() override;

        void SetClearColor(float r, float g, float b, float a = 1.0f);

    private:
        std::shared_ptr<Window> m_window;
        glm::vec4 m_clearColor;
    };
}
