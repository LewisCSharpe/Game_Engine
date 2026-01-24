#include "Texture.h"

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image/stb_image.h>

namespace ENGINE
{
    Texture::Texture(const std::string& _path) : m_dirty(true), m_size(0), m_id(0), m_filter(TextureFilter::Nearest)
    {
        load(_path);
    }
    Texture::Texture(glm::ivec2 _size) : m_dirty(true), m_size(_size), m_id(0), m_filter(TextureFilter::Linear)
    {
        m_data.resize(_size.x * _size.y * 4, 0.0f); // 4 channels (RGBA)
        glGenTextures(1, &m_id);
        glBindTexture(GL_TEXTURE_2D, m_id);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, _size.x, _size.y, 0, GL_RGBA, GL_UNSIGNED_BYTE, m_data.data());
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glBindTexture(GL_TEXTURE_2D, 0);
    }

    Texture::Texture(const glm::vec4& color) : m_dirty(true), m_size(1, 1), m_id(0), m_filter(TextureFilter::Nearest)
    {
        m_data.resize(4);
        SetColor(color);
    }

    Texture::Texture(const Texture& _copy)
        : m_dirty(true), m_data(_copy.m_data), m_size(_copy.m_size), m_id(0), m_filter(_copy.m_filter)
    {
    }

    Texture& Texture::operator=(const Texture& _assign)
    {
        if (this != &_assign)
        {
            m_dirty = true;
            m_data = _assign.m_data;
            m_size = _assign.m_size;
            m_filter = _assign.m_filter;
            if (m_id)
            {
                glDeleteTextures(1, &m_id);
                m_id = 0;
            }
        }
        return *this;
    }

    Texture::~Texture()
    {
        if (m_id)
        {
            glDeleteTextures(1, &m_id);
        }
    }

    void Texture::size(glm::ivec2 _size)
    {
        m_size = _size;
        m_data.resize(_size.x * _size.y * 4, 0.0f); // 4 channels (RGBA)
        m_dirty = true;
    }

    glm::ivec2 Texture::size() const
    {
        return m_size;
    }

    void Texture::load(const std::string& _path)
    {
        // Normalize the path for consistency
        std::string normalizedPath = _path;
        std::replace(normalizedPath.begin(), normalizedPath.end(), '\\', '/');

        int width, height, channels;
        stbi_set_flip_vertically_on_load(true); 
        unsigned char* data = stbi_load(_path.c_str(), &width, &height, &channels, 4); // Force RGBA

        if (data)
        {
            m_size = glm::ivec2(width, height);
            m_data.assign(data, data + width * height * 4);
            stbi_image_free(data);
            m_dirty = true;
            std::cout << "Loaded texture: " << _path << " (" << width << "x" << height << ")" << std::endl;
        }
        else
        {
            std::string error = "Failed to load texture: " + _path;
            if (stbi_failure_reason())
            {
                error += " - " + std::string(stbi_failure_reason());
            }
            throw std::runtime_error(error);
        }
    }

    void Texture::SetColor(const glm::vec4& _color)
    {
        if (m_size.x != 1 || m_size.y != 1)
        {
            // resize to 1x1 if needed
            m_size = glm::ivec2(1, 1);
            m_data.resize(4);
        }

        m_data[0] = static_cast<unsigned char>(_color.r * 255);
        m_data[1] = static_cast<unsigned char>(_color.g * 255);
        m_data[2] = static_cast<unsigned char>(_color.b * 255);
        m_data[3] = static_cast<unsigned char>(_color.a * 255);
        m_dirty = true;
    }

    void Texture::UploadData(const unsigned char* data, int width, int height)
    {
        m_size = glm::ivec2(width, height);
        m_data.assign(data, data + width * height * 4);
        m_dirty = true;
    }

    void Texture::ClearData()
    {
        // clear pixel data after upload to save memory
        if (m_id != 0 && !m_dirty)
        {
            m_data.clear();
            m_data.shrink_to_fit();
        }
    }

    void Texture::SetFilter(TextureFilter _filter)
    {
        if (m_filter == _filter)
        {
            return;
        }
           
        m_filter = _filter;

        if (m_id != 0 && !m_dirty)
        {
            glBindTexture(GL_TEXTURE_2D, m_id);
            if (m_filter == TextureFilter::Linear && (m_size.x > 1 || m_size.y > 1))
            {
                glGenerateMipmap(GL_TEXTURE_2D);
            }
            applyFilterParams();
            glBindTexture(GL_TEXTURE_2D, 0);
        }
    }

    void Texture::applyFilterParams()
    {
        if (m_size.x <= 1 && m_size.y <= 1)
        {
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
            return;
        }
        if (m_filter == TextureFilter::Nearest)
        {
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        }
        else
        {
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        }
    }

    GLuint Texture::id()
    {
        if (!m_id)
        {
            glGenTextures(1, &m_id);
            if (!m_id)
            {
                throw std::runtime_error("Failed to generate texture ID");
            }
        }
        if (m_dirty) // if dirty create and bind a texture
        {
            glBindTexture(GL_TEXTURE_2D, m_id);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, m_size.x, m_size.y, 0, GL_RGBA, GL_UNSIGNED_BYTE, m_data.data());

            // Generate mipmaps only for linear filtering (nearest = pixelated, no mipmaps)
            if (m_filter == TextureFilter::Linear && (m_size.x > 1 || m_size.y > 1))
            {
                glGenerateMipmap(GL_TEXTURE_2D);
            }

            applyFilterParams();
            
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

            glBindTexture(GL_TEXTURE_2D, 0); // unbind
            m_dirty = false;
        }
        return m_id;
    }
}

