#pragma once

#include <string>
#include <SDL2/SDL_mixer.h>

namespace ENGINE
{
    /**
     * @brief Audio class for loading and storing audio files
     * Wraps SDL_mixer's Mix_Chunk for MP3 files (supports multiple simultaneous playback)
     */
    class Audio
    {
    public:
        Audio(const std::string& path);
        ~Audio();

        // Delete copy constructor and assignment operator (Mix_Chunk is not copyable)
        Audio(const Audio&) = delete;
        Audio& operator=(const Audio&) = delete;

        // Get the SDL_mixer chunk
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
