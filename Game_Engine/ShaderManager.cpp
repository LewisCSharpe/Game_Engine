#include "ShaderManager.h"

namespace ENGINE
{
    void ShaderManager::RegisterShader(const std::string& shaderName, std::shared_ptr<Shader> shader)
    {
        std::unordered_map<std::string, ShaderManager::UniformSetter> uniforms = {};
        mShaders[shaderName] = { shader, uniforms };
    }

    bool ShaderManager::CheckIfShaderRegistered(const std::string& shaderName)
    {
        auto it = mShaders.find(shaderName);
        bool found = false;
        if (it != mShaders.end())
        {
            found = true;
        }
        return found;
    }
    bool ShaderManager::CheckIfUniformRegistered(const std::string& shaderName, const std::string& uniformName)
    {
        bool found = false;
        auto it = mShaders.find(shaderName);
        if (it != mShaders.end())
        {
            ShaderData& shaderData = it->second;
            auto uniformname = shaderData.uniformSetter.find(uniformName);
            if (uniformname != shaderData.uniformSetter.end())
            {
                found = true;
            }
        }

        return found;
    }

    void ShaderManager::SetShaderUniforms(const std::string& shaderName)
    {
        auto it = mShaders.find(shaderName);
        if (it != mShaders.end())
        {
            ShaderData& shaderData = it->second;
            shaderData.shader->Use();

            for (auto& uniform : shaderData.uniformSetter)
            {
                uniform.second(shaderData.shader);
            }
        }
    }

    void ShaderManager::ClearAllUniforms()
    {
        for (auto& shaderEntry : mShaders)
        {
            shaderEntry.second.uniformSetter.clear();
        }
    }

    void ShaderManager::ClearUniform(const std::string& shaderName, const std::string& uniformName)
    {
        auto it = mShaders.find(shaderName);
        if (it != mShaders.end())
        {
            ShaderData& shaderData = it->second;
            auto uniformname = shaderData.uniformSetter.find(uniformName);
            if (uniformname != shaderData.uniformSetter.end())
            {
                shaderData.uniformSetter.clear();
            }
        }
    }

    std::shared_ptr<Shader> ShaderManager::GetShader(const std::string& shaderName)
    {
        auto it = mShaders.find(shaderName);
        if (it != mShaders.end())
        {
            return it->second.shader;
        }
        throw std::runtime_error("Shader name not recognised");
        return nullptr;
    }

    void ShaderManager::SetLights(const std::string& shaderName, const std::vector<Light>& lights)
    {
        auto it = mShaders.find(shaderName);
        if (it != mShaders.end())
        {
            auto shader = it->second.shader;
            shader->Use();

            // Set light count
            shader->SetUniform("uLightCount", (int)lights.size());

            // Set each light's properties
            for (int i = 0; i < lights.size() && i < 16; i++) // do not go over max light count of 16
            {
                std::string lightIndexed = "uLights[" + std::to_string(i) + "].";
                shader->SetUniform(lightIndexed + "position", lights[i].position);
                shader->SetUniform(lightIndexed + "diffuse", lights[i].diffuse);
                shader->SetUniform(lightIndexed + "specular", lights[i].specular);
                shader->SetUniform(lightIndexed + "intensity", lights[i].intensity);
            }
        }
    }

    template<typename Type>
    void ShaderManager::AddUniform(const std::string& shaderName, const std::string& uniformName, std::function<Type()> valueGetter)
    {
        auto it = mShaders.find(shaderName);
        if (it != mShaders.end())
        {
            ShaderData& shaderData = it->second;

            shaderData.uniformSetter[uniformName] = [valueGetter, uniformName](std::shared_ptr<Shader> shader)
                { shader->SetUniform(uniformName, valueGetter()); };
        }
    }


    // AddUniform variations for different uniform types
    template void ShaderManager::AddUniform<glm::mat4>(const std::string&, const std::string&, std::function<glm::mat4()>);
    template void ShaderManager::AddUniform<glm::vec4>(const std::string&, const std::string&, std::function<glm::vec4()>);
    template void ShaderManager::AddUniform<glm::vec3>(const std::string&, const std::string&, std::function<glm::vec3()>);
    template void ShaderManager::AddUniform<glm::vec2>(const std::string&, const std::string&, std::function<glm::vec2()>);
    template void ShaderManager::AddUniform<float>(const std::string&, const std::string&, std::function<float()>);
    template void ShaderManager::AddUniform<int>(const std::string&, const std::string&, std::function<int()>);
    template void ShaderManager::AddUniform<bool>(const std::string&, const std::string&, std::function<bool()>);
}

