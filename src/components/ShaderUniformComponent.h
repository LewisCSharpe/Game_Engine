#pragma once

#include "Component.h"
#include "Shader.h"
#include <glm/glm.hpp>
#include <memory>
#include <string>
#include <functional>
#include <unordered_map>

namespace ENGINE
{
    /**
     * @brief Component for managing shader uniforms per entity
     */
    class ShaderUniformComponent : public Component
    {
    public:
        ShaderUniformComponent();

        /**
         * @brief Set static uniform value
         */
        template<typename T>
        void SetUniform(const std::string& uniformName, const T& value);

        /**
         * @brief Set dynamic uniform with value getter function
         */
        template<typename T>
        void SetDynamicUniform(const std::string& uniformName, std::function<T()> valueGetter);

        /**
         * @brief Apply all uniforms to shader
         */
        void ApplyUniforms(std::shared_ptr<Shader> shader);

        /**
         * @brief Clear all uniforms
         */
        void ClearUniforms();

        /**
         * @brief Set shader name for these uniforms
         */
        void SetShaderName(const std::string& shaderName) { m_shaderName = shaderName; }

        /**
         * @brief Get shader name
         */
        const std::string& GetShaderName() const { return m_shaderName; }

    private:
        std::string m_shaderName;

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

        /**
         * @brief Store dynamic uniforms
         */
        std::unordered_map<std::string, std::function<void(std::shared_ptr<Shader>)>> m_dynamicUniforms;

        /**
         * @brief Helper to convert and set uniform
         */
        void ApplyUniform(std::shared_ptr<Shader> shader, const std::string& name, const UniformValue& value);
    };
}
