#include "Audio.h"
#include <iostream>
#include <stdexcept>

namespace ENGINE
{
    Audio::Audio(const std::string& path)
        : m_path(path)
    {
        // Use Mix_LoadWAV which can load MP3 files (if MP3 support is initialized)
        // This allows multiple simultaneous playback via channels
        m_chunk = Mix_LoadWAV(path.c_str());
        if (!m_chunk)
        {
            std::string error = "Failed to load audio file: " + path;
            if (Mix_GetError())
            {
                error += " - " + std::string(Mix_GetError());
            }
            throw std::runtime_error(error);
        }
    }

    Audio::~Audio()
    {
        if (m_chunk)
        {
            Mix_FreeChunk(m_chunk);
            m_chunk = nullptr;
        }
    }
}
