#pragma once

#include <string>
#include <SDL2/SDL_mixer.h>

namespace ENGINE
{
    /**
     * @brief Audio class for loading and storing audio files using SDL_Mixer
     */
    class Audio
    {
    public:
        Audio(const std::string& path);
        ~Audio();

        // delete copy constructor and assignment operator as Mix_Chunk is not copyable
        Audio(const Audio&) = delete;
        Audio& operator=(const Audio&) = delete;

        Mix_Chunk* GetChunk() const { return m_chunk; }

        // Check if audio is valid
        bool IsValid() const { return m_chunk != nullptr; }

        // Get the file path
        const std::string& GetPath() const { return m_path; }

    private:
        Mix_Chunk* m_chunk = nullptr;
        std::string m_path;
    };
}
