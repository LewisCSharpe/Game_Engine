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
    /**
     * @brief Shader class for OpenGL shader programs
     */
    class Shader
    {
    public:
        Shader();
        /**
         * @brief Construct shader with vertex and fragment source
         */
        Shader(const std::string& vertexSrc, const std::string& fragmentSrc);
        ~Shader();
        /**
         * @brief Use shader program
         */
        void Use();

        /**
         * @brief Set mat4 uniform
         */
        void SetUniform(const std::string& name, const glm::mat4& value);
        /**
         * @brief Set vec4 uniform
         */
        void SetUniform(const std::string& name, const glm::vec4& value);
        /**
         * @brief Set vec3 uniform
         */
        void SetUniform(const std::string& name, const glm::vec3& value);
        /**
         * @brief Set vec2 uniform
         */
        void SetUniform(const std::string& name, const glm::vec2& value);
        /**
         * @brief Set float uniform
         */
        void SetUniform(const std::string& name, float value);
        /**
         * @brief Set int uniform
         */
        void SetUniform(const std::string& name, int value);
        /**
         * @brief Set bool uniform
         */
        void SetUniform(const std::string& name, bool value);

        /**
         * @brief Get uniform location
         */
        GLint getUniformLocation(const std::string& _name);
        /**
         * @brief Load shader file
         */
        std::string LoadShaderFile(const std::string& _filePath);

        /**
         * @brief Get shader program ID
         */
        GLuint getProgramId() { return m_programId; }

    private:
        /**
         * @brief Create shader program
         */
        void create();
        /**
         * @brief Compile shader
         */
        GLuint compileShader(GLenum type, const char* src);
        GLuint m_programId;

        const char* m_vertexSrc;
        const char* m_fragmentSrc;
        std::string vertexSrcString;
        std::string fragmentSrcString;

        bool m_dirty;
    };
}

