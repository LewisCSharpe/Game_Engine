#include "AudioSourceComponent.h"
#include "GameObject.h"
#include "ResourceManager.h"
#include "Audio.h"
#include <SDL2/SDL_mixer.h>
#include <glm/glm.hpp>

namespace ENGINE
{
    AudioSourceComponent::AudioSourceComponent()
        : m_volume(1.0f)
        , m_loop(false)
        , m_playOnStart(false)
        , m_useProximity(true)
        , m_radius(10.0f)
        , m_falloffGradient(1.0f)
        , m_channel(-1)
        , m_playOnStartTriggered(false)
        , m_playRequested(false)
        , m_stopRequested(false)
        , m_lastLoopState(false)
    {
    }

    void AudioSourceComponent::OnStart()
    {
        // Load audio if path is set
        if (!m_audioPath.empty() && !m_audio)
        {
            SetAudioPath(m_audioPath);
        }

        // Play on start if enabled
        if (m_playOnStart && m_audio)
        {
            Play();
        }
    }

    void AudioSourceComponent::OnDestroy()
    {
        // Immediately stop audio if channel is assigned
        // This ensures audio stops even if component is removed from GameObject
        if (m_channel >= 0)
        {
            Mix_HaltChannel(m_channel);
            m_channel = -1;
        }
        
        Stop();
        m_audio.reset();
    }

    void AudioSourceComponent::SetAudioPath(const std::string& audioPath)
    {
        m_audioPath = audioPath;
        
        if (!audioPath.empty())
        {
            auto& resourceManager = ResourceManager::GetInstance();
            m_audio = resourceManager.GetAudio(audioPath);
            
            if (!m_audio)
            {
                std::cerr << "AudioSourceComponent: Failed to load audio: " << audioPath << std::endl;
            }
        }
        else
        {
            m_audio.reset();
        }
    }

    void AudioSourceComponent::SetVolume(float volume)
    {
        m_volume = glm::clamp(volume, 0.0f, 1.0f);
    }

    void AudioSourceComponent::SetLoop(bool loop)
    {
        // If audio is not currently playing, update last loop state immediately
        // This prevents false loop state change detection when audio starts next time
        if (!IsPlaying())
        {
            m_lastLoopState = loop;
        }
        m_loop = loop;
    }

    bool AudioSourceComponent::GetLastLoopState() const { return m_lastLoopState; }
    void AudioSourceComponent::SetLastLoopState(bool state) { m_lastLoopState = state; }

    void AudioSourceComponent::SetPlayOnStart(bool playOnStart)
    {
        m_playOnStart = playOnStart;
    }

    void AudioSourceComponent::SetUseProximity(bool useProximity)
    {
        m_useProximity = useProximity;
    }

    void AudioSourceComponent::SetRadius(float radius)
    {
        m_radius = (radius < 0.1f) ? 0.1f : radius;  // Clamp to minimum 0.1
    }

    void AudioSourceComponent::SetFalloffGradient(float falloffGradient)
    {
        m_falloffGradient = (falloffGradient < 0.0f) ? 0.0f : falloffGradient;  // Clamp to minimum 0.0
    }

    void AudioSourceComponent::Play()
    {
        m_playRequested = true;
        m_stopRequested = false;
    }

    void AudioSourceComponent::Stop()
    {
        m_stopRequested = true;
        m_playRequested = false;
    }

    bool AudioSourceComponent::IsPlaying() const
    {
        // Check if channel is valid and actually playing in SDL_mixer
        if (m_channel >= 0)
        {
            // Verify the channel is still playing (handles case where audio was stopped externally)
            return (Mix_Playing(m_channel) != 0);
        }
        return false;
    }

    glm::vec3 AudioSourceComponent::GetPosition() const
    {
        auto parent = GetParent().lock();
        if (parent)
        {
            auto gameObject = std::dynamic_pointer_cast<GameObject>(parent);
            if (gameObject)
            {
                auto transform = gameObject->GetComponent<TransformComponent>();
                if (transform)
                {
                    return transform->GetWorldPosition();
                }
            }
        }
        return glm::vec3(0.0f);
    }
}
