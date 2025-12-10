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
        // Used for lighting shaders
        struct Light
        {
            glm::vec3 position;
            glm::vec3 diffuse;
            glm::vec3 specular;
            float intensity;
        };

        // Used to set uniforms using object values
        using UniformSetter = std::function<void(std::shared_ptr<Shader>)>;

        void RegisterShader(const std::string& shaderName, std::shared_ptr<Shader> shader);

        // Returns check if uniform is allready registered with shader
        bool CheckIfUniformRegistered(const std::string& shaderName, const std::string& uniformName);

        // Set specified uniforms for shader on draw
        void SetShaderUniforms(const std::string& shaderName);

        // Clear induvidual uniform
        void ClearUniform(const std::string& shaderName, const std::string& uniformName);

        // Clear all uniforms (for new scene load)
        void ClearAllUniforms();
        void SetLights(const std::string& shaderName, const std::vector<Light>& lights);

        // Returns check if shader is allready registered
        bool CheckIfShaderRegistered(const std::string& shaderName);

        // Get shader that has been loaded into shader manager using shader name key
        std::shared_ptr<Shader> GetShader(const std::string& shaderName);

        // Add uniform to shader
        // uses template for different uniform types
        template<typename Type>
        void AddUniform(const std::string& shaderName, const std::string& uniformName,
            std::function<Type()> valueGetter);

    private:
        struct ShaderData
        {
            std::shared_ptr<Shader> shader;
            std::unordered_map<std::string, UniformSetter> uniformSetter;
        };
        std::unordered_map<std::string, ShaderData> mShaders;
    };

}

