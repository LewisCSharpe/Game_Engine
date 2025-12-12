#pragma once

#include "Component.h"
#include "ShaderManager.h"
#include <glm/glm.hpp>
#include <memory>
#include <string>
#include <functional>
#include <unordered_map>

namespace ENGINE
{
    /**
     * @brief Component for managing shader uniforms per entity
     * Allows entities to set custom uniforms for their shaders
     */
    class ShaderUniformComponent : public Component
    {
    public:
        ShaderUniformComponent();

        // Template method for setting uniforms (compile-time type safety)
        template<typename T>
        void SetUniform(const std::string& uniformName, const T& value);

        template<typename T>
        void SetDynamicUniform(const std::string& uniformName, std::function<T()> valueGetter);

        // Apply all uniforms to shader (called by RenderSystem)
        void ApplyUniforms(std::shared_ptr<Shader> shader);

        // Clear all uniforms
        void ClearUniforms();

        // Set the shader name these uniforms belong to
        void SetShaderName(const std::string& shaderName) { m_shaderName = shaderName; }
        const std::string& GetShaderName() const { return m_shaderName; }

    private:
        std::string m_shaderName;

        // Store static uniforms
        struct UniformValue
        {
            enum Type { FLOAT, INT, BOOL, VEC2, VEC3, VEC4, MAT4 };
            Type type;
            union
            {
                float floatValue;
                int intValue;
                bool boolValue;
                glm::vec2 vec2Value;
                glm::vec3 vec3Value;
                glm::vec4 vec4Value;
                glm::mat4 mat4Value;
            };
        };

        std::unordered_map<std::string, UniformValue> m_staticUniforms;

        // Store dynamic uniforms (lambda functions)
        std::unordered_map<std::string, std::function<void(std::shared_ptr<Shader>)>> m_dynamicUniforms;

        // Helper to convert and set uniform
        void ApplyUniform(std::shared_ptr<Shader> shader, const std::string& name, const UniformValue& value);
    };
}
