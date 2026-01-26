#pragma once

#include "Core.h"
#include "AudioSourceComponent.h"
#include "AudioListenerComponent.h"
#include "GameObject.h"
#include <vector>
#include <SDL2/SDL_mixer.h>

namespace ENGINE
{
    /**
     * @brief Audio system that manages audio playback and proximity-based volume
     */
    class AudioSystem
    {
    public:
        AudioSystem();
        ~AudioSystem();

        /**
         * @brief Initialize SDL_mixer
         */
        bool Initialize();

        /**
         * @brief Shutdown SDL_mixer
         */
        void Shutdown();

        /**
         * @brief Update audio sources from scene GameObjects
         * Should be called each frame to update proximity based volume and handle playback
         */
        void Update(const std::vector<GameObjectPtr>& gameObjects);

        /**
         * @brief Check if audio system is initialized
         */
        bool IsInitialized() const { return m_initialized; }

        /**
         * @brief Stop all currently playing audio and reset all channels
         * Useful when switching between editor and game mode
         * @param Optional list of game objects to clear audio source channel references
         */
        void StopAllAudio(const std::vector<GameObjectPtr>& gameObjects = {});

    private:
        /**
         * @brief Find all AudioListenerComponents in scene
         */
        std::vector<glm::vec3> GetListenerPositions(const std::vector<GameObjectPtr>& gameObjects) const;

        /**
         * @brief Calculate proximity-based volume for an audio source
         */
        float CalculateProximityVolume(const glm::vec3& sourcePos, const glm::vec3& listenerPos,
            float radius, float falloffGradient, float baseVolume) const;

        /**
         * @brief Allocate a free channel for audio playback
         */
        int AllocateChannel();

        /**
         * @brief Free a channel when audio stops
         */
        void FreeChannel(int channel);

        /**
         * @brief Update volume for a playing audio source
         */
        void UpdateSourceVolume(std::shared_ptr<AudioSourceComponent> source, float calculatedVolume);

        /**
         * @brief Stop audio source playback
         */
        void StopAudioSource(std::shared_ptr<AudioSourceComponent> audioSource);
        /**
         * @brief Start audio source playback
         */
        bool StartAudioSource(std::shared_ptr<AudioSourceComponent> audioSource, const std::vector<glm::vec3>& listenerPositions);
        /**
         * @brief Find nearest listener to audio source
         */
        glm::vec3 FindNearestListener(const glm::vec3& sourcePos, const std::vector<glm::vec3>& listenerPositions) const;

        bool m_initialized = false;
        static const int MAX_CHANNELS = 32;  // maximum number of simultaneous audio channels
        std::vector<bool> m_channelInUse;  // track which channels are in use
    };
}
