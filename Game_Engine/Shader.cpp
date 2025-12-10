#include "Shader.h"
#include <vector>
#include <stdexcept>
#include <iostream>

namespace ENGINE
{
    Shader::Shader() : m_programId(0), m_dirty(true)
    {
        // Default shader paths - adjust these based on your project structure
        vertexSrcString = LoadShaderFile("./Resources/shaders/Default-VS.vs");
        fragmentSrcString = LoadShaderFile("./Resources/shaders/Default-FS.fs");

        m_vertexSrc = vertexSrcString.c_str();
        m_fragmentSrc = fragmentSrcString.c_str();

        if (vertexSrcString.empty() || fragmentSrcString.empty())
        {
            std::cerr << "Warning: Default shader files not found, using built-in defaults" << std::endl;

            // Fallback to basic shaders
            vertexSrcString = R"(
            #version 330 core
            layout (location = 0) in vec3 aPosition;
            layout (location = 1) in vec2 aTexCoords;
            
            uniform mat4 uModel;
            uniform mat4 uView;
            uniform mat4 uProjection;
            
            out vec2 TexCoords;
            
            void main()
            {
                gl_Position = uProjection * uView * uModel * vec4(aPosition, 1.0);
                TexCoords = aTexCoords;
            }
        )";

            fragmentSrcString = R"(
            #version 330 core
            in vec2 TexCoords;
            out vec4 FragColor;
            
            uniform sampler2D uTexture;
            uniform vec4 uColor;
            
            void main()
            {
                FragColor = texture(uTexture, TexCoords) * uColor;
            }
        )";

            m_vertexSrc = vertexSrcString.c_str();
            m_fragmentSrc = fragmentSrcString.c_str();
        }

        std::cout << "Default Shader created" << std::endl;
    }

    Shader::Shader(const std::string& vertexSrc, const std::string& fragmentSrc)
        : m_programId(0), m_dirty(true)
    {
        vertexSrcString = LoadShaderFile(vertexSrc);
        fragmentSrcString = LoadShaderFile(fragmentSrc);

        m_vertexSrc = vertexSrcString.c_str();
        m_fragmentSrc = fragmentSrcString.c_str();

        if (vertexSrcString.empty() || fragmentSrcString.empty())
        {
            std::cerr << "Failed to load shader files: "
                << vertexSrc << " or " << fragmentSrc << std::endl;
            throw std::runtime_error("Failed to load shader files");
        }
        else
        {
            std::cout << "Shader loaded - Vertex: " << vertexSrc
                << "\nFragment: " << fragmentSrc << std::endl;
        }
    }

    Shader::~Shader()
    {
        if (m_programId)
        {
            glUseProgram(0);
            glDeleteProgram(m_programId);
            std::cout << "Shader program deleted" << std::endl;
        }
    }

    void Shader::Use()
    {
        if (m_dirty)
        {
            create();
        }
        // Make sure the current program is bound
        glUseProgram(m_programId);
    }

    GLint Shader::getUniformLocation(const std::string& _name)
    {
        if (m_dirty)
        {
            create();
        }
        GLint location = glGetUniformLocation(m_programId, _name.c_str());
        if (location == -1)
        {
            std::cerr << "Warning: Uniform '" << _name << "' not found in shader program" << std::endl;
        }
        return location;
    }

    void Shader::create()
    {
        // Create a new vertex shader, attach source code, compile it and check for errors
        // Create a new fragment shader, attach source code, compile it and check for errors
        GLuint vertexShader = compileShader(GL_VERTEX_SHADER, m_vertexSrc);
        GLuint fragmentShader = compileShader(GL_FRAGMENT_SHADER, m_fragmentSrc);

        // Create new shader program and attach our shader objects
        m_programId = glCreateProgram();
        if (!m_programId)
        {
            throw std::runtime_error("Failed to create shader program");
        }

        glAttachShader(m_programId, vertexShader);
        glAttachShader(m_programId, fragmentShader);

        // Ensure the VAO "position" attribute stream gets set as the first position during the link.
        glBindAttribLocation(m_programId, 0, "aPosition");
        glBindAttribLocation(m_programId, 1, "aTexCoords"); // connect texCoord attribute with the second attribute stream within VAO

        // Perform the link and check for failure
        GLint success = 0;
        glLinkProgram(m_programId);
        glGetProgramiv(m_programId, GL_LINK_STATUS, &success);
        if (!success)
        {
            GLint maxLength = 0;
            glGetProgramiv(m_programId, GL_INFO_LOG_LENGTH, &maxLength);

            std::vector<GLchar> infoLog(maxLength);
            glGetProgramInfoLog(m_programId, maxLength, &maxLength, &infoLog[0]);

            glDeleteProgram(m_programId);
            m_programId = 0;

            std::string errorMessage = "Failed to link shader program:\n";
            errorMessage += std::string(infoLog.begin(), infoLog.end());
            throw std::runtime_error(errorMessage);
        }

        // Detach and destroy the shader objects. These are no longer needed
        // because we now have a complete shader program.
        glDetachShader(m_programId, vertexShader);
        glDeleteShader(vertexShader);
        glDetachShader(m_programId, fragmentShader);
        glDeleteShader(fragmentShader);

        m_dirty = false;
        std::cout << "Shader program created successfully (ID: " << m_programId << ")" << std::endl;
    }

    GLuint Shader::compileShader(GLenum type, const char* src)
    {
        if (!src || strlen(src) == 0)
        {
            throw std::runtime_error("Shader source is empty");
        }

        GLuint shaderId = glCreateShader(type);
        glShaderSource(shaderId, 1, &src, NULL);
        glCompileShader(shaderId);

        GLint success = 0;
        glGetShaderiv(shaderId, GL_COMPILE_STATUS, &success);
        if (!success)
        {
            GLint maxLength = 0;
            glGetShaderiv(shaderId, GL_INFO_LOG_LENGTH, &maxLength);

            std::vector<GLchar> errorLog(maxLength);
            glGetShaderInfoLog(shaderId, maxLength, &maxLength, &errorLog[0]);

            std::string shaderType;
            switch (type)
            {
            case GL_VERTEX_SHADER:
                shaderType = "Vertex";
                break;
            case GL_FRAGMENT_SHADER:
                shaderType = "Fragment";
                break;
            case GL_GEOMETRY_SHADER:
                shaderType = "Geometry";
                break;
            default:
                shaderType = "Unknown";
                break;
            }

            glDeleteShader(shaderId);

            std::string errorMessage = "Failed to compile " + shaderType + " shader:\n";
            errorMessage += std::string(errorLog.begin(), errorLog.end());
            errorMessage += "\n\nShader code:\n";
            errorMessage += src;

            std::cerr << errorMessage << std::endl;
            throw std::runtime_error("Failed to compile " + shaderType + " shader");
        }

        return shaderId;
    }

    std::string Shader::LoadShaderFile(const std::string& _filePath)
    {
        std::string shaderData;
        std::ifstream fileStream(_filePath, std::ios::in);

        if (!fileStream.is_open())
        {
            std::cerr << "Could not open shader file: " << _filePath << std::endl;
            return "";
        }

        try
        {
            std::stringstream stream;
            stream << fileStream.rdbuf();
            shaderData = stream.str();
            fileStream.close();

            // Add version directive if not present (for compatibility)
            if (shaderData.find("#version") == std::string::npos)
            {
                shaderData = "#version 330 core\n" + shaderData;
            }
        }
        catch (std::ifstream::failure& e)
        {
            std::cerr << "Shader read error for shader file: " << _filePath
                << " - " << e.what() << std::endl;
            return "";
        }

        return shaderData;
    }

    void Shader::SetUniform(const std::string& name, const glm::mat4& value)
    {
        Use();
        GLint location = getUniformLocation(name);
        if (location != -1)
        {
            glUniformMatrix4fv(location, 1, GL_FALSE, glm::value_ptr(value));
        }
    }

    void Shader::SetUniform(const std::string& name, const glm::vec4& value)
    {
        Use();
        GLint location = getUniformLocation(name);
        if (location != -1)
        {
            glUniform4fv(location, 1, glm::value_ptr(value));
        }
    }

    void Shader::SetUniform(const std::string& name, const glm::vec3& value)
    {
        Use();
        GLint location = getUniformLocation(name);
        if (location != -1)
        {
            glUniform3fv(location, 1, glm::value_ptr(value));
        }
    }

    void Shader::SetUniform(const std::string& name, const glm::vec2& value)
    {
        Use();
        GLint location = getUniformLocation(name);
        if (location != -1)
        {
            glUniform2fv(location, 1, glm::value_ptr(value));
        }
    }

    void Shader::SetUniform(const std::string& name, float value)
    {
        Use();
        GLint location = getUniformLocation(name);
        if (location != -1)
        {
            glUniform1f(location, value);
        }
    }

    void Shader::SetUniform(const std::string& name, int value)
    {
        Use();
        GLint location = getUniformLocation(name);
        if (location != -1)
        {
            glUniform1i(location, value);
        }
    }

    void Shader::SetUniform(const std::string& name, bool value)
    {
        Use();
        GLint location = getUniformLocation(name);
        if (location != -1)
        {
            glUniform1i(location, value ? 1 : 0);
        }
    }
}
