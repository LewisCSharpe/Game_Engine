#include "ShaderManager.h"

namespace ENGINE
{
    void ShaderManager::RegisterShader(const std::string& shaderName, std::shared_ptr<Shader> shader)
    {
        mShaders[shaderName] = shader;
    }

    bool ShaderManager::CheckIfShaderRegistered(const std::string& shaderName)
    {
        return mShaders.find(shaderName) != mShaders.end();
    }

    std::shared_ptr<Shader> ShaderManager::GetShader(const std::string& shaderName)
    {
        auto it = mShaders.find(shaderName);
        if (it != mShaders.end())
        {
            return it->second;
        }
        throw std::runtime_error("Shader name not recognised: " + shaderName);
        return nullptr;
    }

    void ShaderManager::ClearAllShaders()
    {
        mShaders.clear();
    }
}
