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

        // Initialize SDL_mixer
        bool Initialize();

        // Shutdown SDL_mixer
        void Shutdown();

        /**
         * @brief Update audio sources from scene GameObjects
         * Should be called each frame to update proximity-based volume and handle playback
         */
        void Update(const std::vector<GameObjectPtr>& gameObjects);

        /**
         * @brief Check if audio system is initialized
         */
        bool IsInitialized() const { return m_initialized; }

        /**
         * @brief Stop all currently playing audio and reset all channels
         * Useful when switching between editor and game mode
         * @param gameObjects Optional list of game objects to clear audio source channel references
         */
        void StopAllAudio(const std::vector<GameObjectPtr>& gameObjects = {});

    private:
        // Find all AudioListenerComponents in scene
        std::vector<glm::vec3> GetListenerPositions(const std::vector<GameObjectPtr>& gameObjects) const;

        // Calculate proximity-based volume for an audio source
        float CalculateProximityVolume(const glm::vec3& sourcePos, const glm::vec3& listenerPos,
            float radius, float falloffGradient, float baseVolume) const;

        // Allocate a free channel for audio playback
        int AllocateChannel();

        // Free a channel when audio stops
        void FreeChannel(int channel);

        // Update volume for a playing audio source
        void UpdateSourceVolume(std::shared_ptr<AudioSourceComponent> source, float calculatedVolume);

        // Helper methods for audio playback management
        void StopAudioSource(std::shared_ptr<AudioSourceComponent> audioSource);
        bool StartAudioSource(std::shared_ptr<AudioSourceComponent> audioSource, const std::vector<glm::vec3>& listenerPositions);
        glm::vec3 FindNearestListener(const glm::vec3& sourcePos, const std::vector<glm::vec3>& listenerPositions) const;

        bool m_initialized = false;
        static const int MAX_CHANNELS = 32;  // Maximum number of simultaneous audio channels
        std::vector<bool> m_channelInUse;  // Track which channels are in use
    };
}
