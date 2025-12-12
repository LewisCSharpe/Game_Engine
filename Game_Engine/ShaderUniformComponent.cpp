#include "ShaderUniformComponent.h"
#include "Shader.h"
#include <iostream>

namespace ENGINE
{
    ShaderUniformComponent::ShaderUniformComponent()
        : m_shaderName("")
    {
    }

    // Template implementations
    template<typename T>
    void ShaderUniformComponent::SetUniform(const std::string& uniformName, const T& value)
    {
        // This will be specialized for each type
    }

    template<typename T>
    void ShaderUniformComponent::SetDynamicUniform(const std::string& uniformName, std::function<T()> valueGetter)
    {
        m_dynamicUniforms[uniformName] = [valueGetter, uniformName](std::shared_ptr<Shader> shader) 
            { shader->SetUniform(uniformName, valueGetter()); };
    }

    void ShaderUniformComponent::ApplyUniforms(std::shared_ptr<Shader> shader)
    {
        if (!shader) return;

        // Apply static uniforms
        for (auto& [name, value] : m_staticUniforms)
        {
            ApplyUniform(shader, name, value);
        }

        // Apply dynamic uniforms
        for (auto& [name, setter] : m_dynamicUniforms)
        {
            setter(shader);
        }
    }

    void ShaderUniformComponent::ClearUniforms()
    {
        m_staticUniforms.clear();
        m_dynamicUniforms.clear();
    }

    void ShaderUniformComponent::ApplyUniform(std::shared_ptr<Shader> shader, const std::string& name, const UniformValue& value)
    {
        try
        {
            switch (value.type)
            {
            case UniformValue::FLOAT:
                shader->SetUniform(name, value.floatValue);
                break;
            case UniformValue::INT:
                shader->SetUniform(name, value.intValue);
                break;
            case UniformValue::BOOL:
                shader->SetUniform(name, value.boolValue);
                break;
            case UniformValue::VEC2:
                shader->SetUniform(name, value.vec2Value);
                break;
            case UniformValue::VEC3:
                shader->SetUniform(name, value.vec3Value);
                break;
            case UniformValue::VEC4:
                shader->SetUniform(name, value.vec4Value);
                break;
            case UniformValue::MAT4:
                shader->SetUniform(name, value.mat4Value);
                break;
            }
        }
        catch (const std::exception& e)
        {
            std::cerr << "ShaderUniformComponent: Error setting uniform '"
                << name << "': " << e.what() << std::endl;
        }
    }

    // Template specializations for SetUniform
    template<>
    void ShaderUniformComponent::SetUniform<float>(const std::string& uniformName, const float& value)
    {
        UniformValue uv;
        uv.type = UniformValue::FLOAT;
        uv.floatValue = value;
        m_staticUniforms[uniformName] = uv;
    }

    template<>
    void ShaderUniformComponent::SetUniform<int>(const std::string& uniformName, const int& value)
    {
        UniformValue uv;
        uv.type = UniformValue::INT;
        uv.intValue = value;
        m_staticUniforms[uniformName] = uv;
    }

    template<>
    void ShaderUniformComponent::SetUniform<bool>(const std::string& uniformName, const bool& value)
    {
        UniformValue uv;
        uv.type = UniformValue::BOOL;
        uv.boolValue = value;
        m_staticUniforms[uniformName] = uv;
    }

    template<>
    void ShaderUniformComponent::SetUniform<glm::vec2>(const std::string& uniformName, const glm::vec2& value)
    {
        UniformValue uv;
        uv.type = UniformValue::VEC2;
        uv.vec2Value = value;
        m_staticUniforms[uniformName] = uv;
    }

    template<>
    void ShaderUniformComponent::SetUniform<glm::vec3>(const std::string& uniformName, const glm::vec3& value)
    {
        UniformValue uv;
        uv.type = UniformValue::VEC3;
        uv.vec3Value = value;
        m_staticUniforms[uniformName] = uv;
    }

    template<>
    void ShaderUniformComponent::SetUniform<glm::vec4>(const std::string& uniformName, const glm::vec4& value)
    {
        UniformValue uv;
        uv.type = UniformValue::VEC4;
        uv.vec4Value = value;
        m_staticUniforms[uniformName] = uv;
    }

    template<>
    void ShaderUniformComponent::SetUniform<glm::mat4>(const std::string& uniformName, const glm::mat4& value)
    {
        UniformValue uv;
        uv.type = UniformValue::MAT4;
        uv.mat4Value = value;
        m_staticUniforms[uniformName] = uv;
    }

    // Explicit template instantiation
    template void ShaderUniformComponent::SetUniform<float>(const std::string&, const float&);
    template void ShaderUniformComponent::SetUniform<int>(const std::string&, const int&);
    template void ShaderUniformComponent::SetUniform<bool>(const std::string&, const bool&);
    template void ShaderUniformComponent::SetUniform<glm::vec2>(const std::string&, const glm::vec2&);
    template void ShaderUniformComponent::SetUniform<glm::vec3>(const std::string&, const glm::vec3&);
    template void ShaderUniformComponent::SetUniform<glm::vec4>(const std::string&, const glm::vec4&);
    template void ShaderUniformComponent::SetUniform<glm::mat4>(const std::string&, const glm::mat4&);

    template void ShaderUniformComponent::SetDynamicUniform<float>(const std::string&, std::function<float()>);
    template void ShaderUniformComponent::SetDynamicUniform<int>(const std::string&, std::function<int()>);
    template void ShaderUniformComponent::SetDynamicUniform<bool>(const std::string&, std::function<bool()>);
    template void ShaderUniformComponent::SetDynamicUniform<glm::vec2>(const std::string&, std::function<glm::vec2()>);
    template void ShaderUniformComponent::SetDynamicUniform<glm::vec3>(const std::string&, std::function<glm::vec3()>);
    template void ShaderUniformComponent::SetDynamicUniform<glm::vec4>(const std::string&, std::function<glm::vec4()>);
    template void ShaderUniformComponent::SetDynamicUniform<glm::mat4>(const std::string&, std::function<glm::mat4()>);
}