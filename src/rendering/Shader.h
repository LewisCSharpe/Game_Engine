#pragma once

#include <vector>
#include <string>
#include <iostream>
#include <fstream>
#include <sstream>

#include <GL/glew.h>
#include <glm/glm.hpp>
#include <glm/ext.hpp>

namespace ENGINE
{
    class Shader
    {
    public:
        Shader();
        Shader(const std::string& vertexSrc, const std::string& fragmentSrc);
        ~Shader();
        void Use();

        void SetUniform(const std::string& name, const glm::mat4& value);
        void SetUniform(const std::string& name, const glm::vec4& value);
        void SetUniform(const std::string& name, const glm::vec3& value);
        void SetUniform(const std::string& name, const glm::vec2& value);
        void SetUniform(const std::string& name, float value);
        void SetUniform(const std::string& name, int value);
        void SetUniform(const std::string& name, bool value);

        GLint getUniformLocation(const std::string& _name);
        std::string LoadShaderFile(const std::string& _filePath);

        GLuint getProgramId() { return m_programId; }

    private:
        void create();
        GLuint compileShader(GLenum type, const char* src);
        GLuint m_programId;

        const char* m_vertexSrc;
        const char* m_fragmentSrc;
        std::string vertexSrcString;
        std::string fragmentSrcString;

        bool m_dirty;
    };
}

