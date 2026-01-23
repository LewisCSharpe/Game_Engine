#pragma once

#include "Component.h"
#include "TransformComponent.h"
#include <string>
#include <memory>

namespace ENGINE
{
    // Forward declaration
    class Audio;

    /**
     * @brief Audio source component for playing audio files
     * Similar to Unity's AudioSource component
     */
    class AudioSourceComponent : public Component
    {
    public:
        AudioSourceComponent();
        virtual ~AudioSourceComponent() = default;

        virtual void OnStart() override;
        virtual void OnUpdate(float deltaTime) override {}
        virtual void OnDestroy() override;

        // Audio playback
        void Play();
        void Stop();
        bool IsPlaying() const;

        // Getters
        const std::string& GetAudioPath() const { return m_audioPath; }
        float GetVolume() const { return m_volume; }
        bool GetLoop() const { return m_loop; }
        bool GetPlayOnStart() const { return m_playOnStart; }
        bool GetUseProximity() const { return m_useProximity; }
        float GetRadius() const { return m_radius; }
        float GetFalloffGradient() const { return m_falloffGradient; }
        int GetChannel() const { return m_channel; }
        glm::vec3 GetPosition() const;
        bool GetPlayRequested() const { return m_playRequested; }
        bool GetStopRequested() const { return m_stopRequested; }

        // Setters
        void SetAudioPath(const std::string& audioPath);
        void SetVolume(float volume);
        void SetLoop(bool loop);
        void SetPlayOnStart(bool playOnStart);
        void SetUseProximity(bool useProximity);
        void SetRadius(float radius);
        void SetFalloffGradient(float falloffGradient);
        void SetChannel(int channel) { m_channel = channel; }
        void ClearPlayRequest() { m_playRequested = false; }
        void ClearStopRequest() { m_stopRequested = false; }
        bool GetPlayOnStartTriggered() const { return m_playOnStartTriggered; }
        void SetPlayOnStartTriggered(bool triggered) { m_playOnStartTriggered = triggered; }
        bool GetLastLoopState() const;
        void SetLastLoopState(bool state);

        // Internal use by AudioSystem
        std::shared_ptr<Audio> GetAudio() const { return m_audio; }

    private:
        std::string m_audioPath;
        std::shared_ptr<Audio> m_audio;
        float m_volume = 1.0f;  // 0.0 to 1.0
        bool m_loop = false;
        bool m_playOnStart = false;
        bool m_useProximity = true;  // Default to proximity-based audio
        float m_radius = 10.0f;  // Hearing radius for proximity audio
        float m_falloffGradient = 1.0f;  // Volume falloff curve (1.0 = linear, >1.0 = sharp falloff)
        int m_channel = -1;  // SDL_mixer channel (-1 if not playing)
        bool m_playOnStartTriggered = false;  // Track if play-on-start has already been executed
        bool m_playRequested = false;  // Flag to request playback (set by Play(), cleared by AudioSystem)
        bool m_stopRequested = false;  // Flag to request stopping (set by Stop(), cleared by AudioSystem)
        bool m_lastLoopState = false;  // Track previous loop state to detect changes
    };
}
