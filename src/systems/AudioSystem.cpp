#include "AudioSystem.h"
#include "AudioSourceComponent.h"
#include "AudioListenerComponent.h"
#include "TransformComponent.h"
#include "Audio.h"
#include <iostream>
#include <algorithm>
#include <cmath>
#include <limits>
#include <glm/glm.hpp>

namespace ENGINE
{
    AudioSystem::AudioSystem()
        : m_initialized(false)
        , m_channelInUse(MAX_CHANNELS, false)
    {
    }

    AudioSystem::~AudioSystem()
    {
        Shutdown();
    }

    bool AudioSystem::Initialize()
    {
        if (m_initialized)
        {
            return true;
        }

        // Initialize SDL_mixer for MP3 support
        int audioFlags = MIX_INIT_MP3;
        int initialized = Mix_Init(audioFlags);
        if ((initialized & audioFlags) != audioFlags)
        {
            std::cerr << "AudioSystem: Failed to initialize SDL_mixer MP3 support: " << Mix_GetError() << std::endl;
            std::cerr << "AudioSystem: Requested MP3 support but got: " << initialized << std::endl;
            std::cerr << "AudioSystem: MP3 decoder library (libmpg123) may not be available" << std::endl;
            return false;
        }
        

        // Open audio device
        if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) < 0)
        {
            std::cerr << "AudioSystem: Failed to open audio device: " << Mix_GetError() << std::endl;
            Mix_Quit();
            return false;
        }

        // Allocate channels for multiple simultaneous audio playback
        Mix_AllocateChannels(MAX_CHANNELS);

        m_initialized = true;
        std::cout << "AudioSystem: Initialized (MP3 support, " << MAX_CHANNELS << " channels)" << std::endl;
        return true;
    }

    void AudioSystem::Shutdown()
    {
        if (!m_initialized)
        {
            return;
        }

        // Stop all channels
        Mix_HaltChannel(-1);

        // Close audio device
        Mix_CloseAudio();

        // Quit SDL_mixer
        Mix_Quit();

        m_initialized = false;
        std::cout << "AudioSystem: Shutdown complete" << std::endl;
    }

    void AudioSystem::StopAllAudio(const std::vector<GameObjectPtr>& gameObjects)
    {
        if (!m_initialized)
        {
            return;
        }

        // Stop all channels
        Mix_HaltChannel(-1);

        // Clear channel references in all audio sources
        for (const auto& gameObject : gameObjects)
        {
            if (!gameObject || !gameObject->IsAlive())
                continue;

            auto audioSource = gameObject->GetComponent<AudioSourceComponent>();
            if (audioSource)
            {
                audioSource->SetChannel(-1);
                audioSource->SetLastLoopState(false);  // Reset loop state tracking
                audioSource->ClearPlayRequest();
                audioSource->ClearStopRequest();
            }
        }

        // Reset all channel tracking
        for (int i = 0; i < MAX_CHANNELS; ++i)
        {
            m_channelInUse[i] = false;
        }

    }

    std::vector<glm::vec3> AudioSystem::GetListenerPositions(const std::vector<GameObjectPtr>& gameObjects) const
    {
        std::vector<glm::vec3> positions;

        for (const auto& gameObject : gameObjects)
        {
            if (!gameObject || !gameObject->IsAlive())
                continue;

            auto listener = gameObject->GetComponent<AudioListenerComponent>();
            if (listener)
            {
                positions.push_back(listener->GetPosition());
            }
        }

        return positions;
    }

    float AudioSystem::CalculateProximityVolume(const glm::vec3& sourcePos, const glm::vec3& listenerPos,
        float radius, float falloffGradient, float baseVolume) const
    {
        // Calculate distance
        float distance = glm::length(sourcePos - listenerPos);

        // If outside radius, volume is 0
        if (distance > radius)
        {
            return 0.0f;
        }

        // Calculate normalized distance (0.0 at center, 1.0 at radius)
        float normalizedDistance = distance / radius;

        // Apply falloff gradient: (1.0 - normalizedDistance)^falloffGradient
        // This gives linear falloff when gradient = 1.0, sharper falloff when > 1.0
        float volumeFactor = std::pow(1.0f - normalizedDistance, falloffGradient);

        return baseVolume * volumeFactor;
    }

    int AudioSystem::AllocateChannel()
    {
        for (int i = 0; i < MAX_CHANNELS; ++i)
        {
            if (!m_channelInUse[i])
            {
                m_channelInUse[i] = true;
                return i;
            }
        }
        return -1;  // No free channels
    }

    void AudioSystem::FreeChannel(int channel)
    {
        if (channel >= 0 && channel < MAX_CHANNELS)
        {
            m_channelInUse[channel] = false;
        }
    }

    void AudioSystem::UpdateSourceVolume(std::shared_ptr<AudioSourceComponent> source, float calculatedVolume)
    {
        if (!source || source->GetChannel() < 0)
        {
            return;
        }

        // Convert volume (0.0-1.0) to SDL_mixer volume (0-128)
        int sdlVolume = static_cast<int>(calculatedVolume * 128.0f);
        sdlVolume = std::clamp(sdlVolume, 0, 128);

        Mix_Volume(source->GetChannel(), sdlVolume);
    }

    void AudioSystem::StopAudioSource(std::shared_ptr<AudioSourceComponent> audioSource)
    {
        if (!audioSource || !audioSource->IsPlaying())
        {
            return;
        }

        Mix_HaltChannel(audioSource->GetChannel());
        FreeChannel(audioSource->GetChannel());
        audioSource->SetChannel(-1);
        audioSource->SetLastLoopState(false);
    }

    bool AudioSystem::StartAudioSource(std::shared_ptr<AudioSourceComponent> audioSource, const std::vector<glm::vec3>& listenerPositions)
    {
        if (!audioSource || !audioSource->GetAudio())
        {
            return false;
        }

        // If proximity is enabled, require at least one listener
        if (audioSource->GetUseProximity() && listenerPositions.empty())
        {
            return false;
        }

        int channel = AllocateChannel();
        if (channel < 0)
        {
            return false;
        }

        Mix_Chunk* chunk = audioSource->GetAudio()->GetChunk();
        if (!chunk)
        {
            FreeChannel(channel);
            return false;
        }

        int loops = audioSource->GetLoop() ? -1 : 0;  // -1 = infinite loop, 0 = play once
        if (Mix_PlayChannel(channel, chunk, loops) == -1)
        {
            std::cerr << "AudioSystem: Failed to play audio on channel " << channel 
                      << ": " << Mix_GetError() << std::endl;
            FreeChannel(channel);
            return false;
        }

        audioSource->SetChannel(channel);
        audioSource->SetLastLoopState(audioSource->GetLoop());
        UpdateSourceVolume(audioSource, audioSource->GetVolume());
        return true;
    }

    glm::vec3 AudioSystem::FindNearestListener(const glm::vec3& sourcePos, const std::vector<glm::vec3>& listenerPositions) const
    {
        if (listenerPositions.empty())
        {
            return glm::vec3(0.0f);
        }

        float minDistance = std::numeric_limits<float>::max();
        glm::vec3 nearestListenerPos = listenerPositions[0];

        for (const auto& listenerPos : listenerPositions)
        {
            float distance = glm::length(sourcePos - listenerPos);
            if (distance < minDistance)
            {
                minDistance = distance;
                nearestListenerPos = listenerPos;
            }
        }

        return nearestListenerPos;
    }

    void AudioSystem::Update(const std::vector<GameObjectPtr>& gameObjects)
    {
        if (!m_initialized)
        {
            return;
        }

        // Get all listener positions
        std::vector<glm::vec3> listenerPositions = GetListenerPositions(gameObjects);

        // Process all AudioSourceComponents
        for (const auto& gameObject : gameObjects)
        {
            if (!gameObject || !gameObject->IsAlive())
                continue;

            auto audioSource = gameObject->GetComponent<AudioSourceComponent>();
            if (!audioSource)
                continue;

            // Handle stop requests
            if (audioSource->GetStopRequested())
            {
                StopAudioSource(audioSource);
                audioSource->ClearStopRequest();
            }

            // Handle play requests - restart audio if already playing (for collision sounds, etc.)
            bool playRequested = audioSource->GetPlayRequested();
            if (playRequested && audioSource->IsPlaying())
            {
                StopAudioSource(audioSource);
            }
            audioSource->ClearPlayRequest();

            // Check if audio needs to be started (play-on-start or manual Play() call)
            if (audioSource->GetAudio() && audioSource->GetChannel() < 0)
            {
                bool shouldPlay = false;
                
                // Check if play-on-start was triggered (only once, not every frame)
                if (audioSource->GetPlayOnStart() && !audioSource->GetPlayOnStartTriggered())
                {
                    shouldPlay = true;
                    audioSource->SetPlayOnStartTriggered(true);
                }
                // Check for manual Play() call
                if (playRequested)
                {
                    shouldPlay = true;
                }

                if (shouldPlay)
                {
                    StartAudioSource(audioSource, listenerPositions);
                }
            }

            // Check if loop state changed while playing - need to restart with new loop setting
            if (audioSource->IsPlaying() && audioSource->GetLoop() != audioSource->GetLastLoopState())
            {
                StopAudioSource(audioSource);
                StartAudioSource(audioSource, listenerPositions);
                audioSource->SetLastLoopState(audioSource->GetLoop());
            }

            // Update volume for playing sources
            if (audioSource->IsPlaying())
            {
                // If proximity is enabled but no listeners exist, stop the audio
                if (audioSource->GetUseProximity() && listenerPositions.empty())
                {
                    StopAudioSource(audioSource);
                    continue;
                }

                float calculatedVolume = audioSource->GetVolume();

                // Calculate proximity-based volume if enabled
                if (audioSource->GetUseProximity())
                {
                    glm::vec3 sourcePos = audioSource->GetPosition();
                    glm::vec3 nearestListenerPos = FindNearestListener(sourcePos, listenerPositions);
                    
                    calculatedVolume = CalculateProximityVolume(
                        sourcePos, nearestListenerPos,
                        audioSource->GetRadius(),
                        audioSource->GetFalloffGradient(),
                        audioSource->GetVolume()
                    );
                }

                // Update SDL_mixer volume
                UpdateSourceVolume(audioSource, calculatedVolume);

                // Check if channel stopped playing (for non-looping sounds)
                if (!audioSource->GetLoop() && Mix_Playing(audioSource->GetChannel()) == 0)
                {
                    FreeChannel(audioSource->GetChannel());
                    audioSource->SetChannel(-1);
                    audioSource->SetLastLoopState(false);
                }
            }
        }

        // Cleanup orphaned channels: Check all channels that are marked as in-use
        // and verify they're still associated with valid, alive components
        for (int channel = 0; channel < MAX_CHANNELS; ++channel)
        {
            if (m_channelInUse[channel])
            {
                // Check if channel has a valid owner
                bool foundOwner = false;
                
                for (const auto& gameObject : gameObjects)
                {
                    if (!gameObject || !gameObject->IsAlive())
                        continue;
                    
                    auto audioSource = gameObject->GetComponent<AudioSourceComponent>();
                    if (audioSource && audioSource->GetChannel() == channel)
                    {
                        foundOwner = true;
                        break;
                    }
                }
                
                // If no valid owner found, stop and free the orphaned channel
                if (!foundOwner)
                {
                    // Stop the channel if it's still playing
                    if (Mix_Playing(channel) != 0)
                    {
                        Mix_HaltChannel(channel);
                    }
                    FreeChannel(channel);
                }
            }
        }
    }
}
