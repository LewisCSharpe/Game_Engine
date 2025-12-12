#pragma once

#include <memory>
#include <unordered_map>
#include <functional>
#include <glm/glm.hpp>
#include "Shader.h"

namespace ENGINE
{
    class ShaderManager
    {
    public:
        // Simple shader registry - no uniform management
        void RegisterShader(const std::string& shaderName, std::shared_ptr<Shader> shader);

        // Check if shader is registered
        bool CheckIfShaderRegistered(const std::string& shaderName);

        // Get shader by name
        std::shared_ptr<Shader> GetShader(const std::string& shaderName);

        // Clear all registered shaders
        void ClearAllShaders();

    private:
        std::unordered_map<std::string, std::shared_ptr<Shader>> mShaders;
    };
}

