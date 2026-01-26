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
        /**
         * @brief Construct audio from file path
         */
        Audio(const std::string& path);
        ~Audio();

        /**
         * @brief Delete copy constructor
         */
        Audio(const Audio&) = delete;
        /**
         * @brief Delete assignment operator
         */
        Audio& operator=(const Audio&) = delete;

        /**
         * @brief Get SDL_Mixer chunk
         */
        Mix_Chunk* GetChunk() const { return m_chunk; }

        /**
         * @brief Check if audio is valid
         */
        bool IsValid() const { return m_chunk != nullptr; }

        /**
         * @brief Get audio file path
         */
        const std::string& GetPath() const { return m_path; }

    private:
        Mix_Chunk* m_chunk = nullptr;
        std::string m_path;
    };
}
