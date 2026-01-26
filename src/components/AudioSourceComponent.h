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
     */
    class AudioSourceComponent : public Component
    {
    public:
        AudioSourceComponent();
        virtual ~AudioSourceComponent() = default;

        /**
         * @brief Initialize audio source component
         */
        virtual void OnStart() override;
        /**
         * @brief Update audio source component
         */
        virtual void OnUpdate(float deltaTime) override {}
        /**
         * @brief Cleanup audio source component
         */
        virtual void OnDestroy() override;

        /**
         * @brief Start playing audio
         */
        void Play();
        /**
         * @brief Stop playing audio
         */
        void Stop();
        /**
         * @brief Check if audio is currently playing
         */
        bool IsPlaying() const;

        /**
         * @brief Get audio file path
         */
        const std::string& GetAudioPath() const { return m_audioPath; }
        /**
         * @brief Get volume level
         */
        float GetVolume() const { return m_volume; }
        /**
         * @brief Get loop state
         */
        bool GetLoop() const { return m_loop; }
        /**
         * @brief Get play on start flag
         */
        bool GetPlayOnStart() const { return m_playOnStart; }
        /**
         * @brief Get proximity audio flag
         */
        bool GetUseProximity() const { return m_useProximity; }
        /**
         * @brief Get proximity radius
         */
        float GetRadius() const { return m_radius; }
        /**
         * @brief Get falloff gradient
         */
        float GetFalloffGradient() const { return m_falloffGradient; }
        /**
         * @brief Get audio channel
         */
        int GetChannel() const { return m_channel; }
        /**
         * @brief Get world position from TransformComponent
         */
        glm::vec3 GetPosition() const;
        /**
         * @brief Get play request flag
         */
        bool GetPlayRequested() const { return m_playRequested; }
        /**
         * @brief Get stop request flag
         */
        bool GetStopRequested() const { return m_stopRequested; }

        /**
         * @brief Set audio file path
         */
        void SetAudioPath(const std::string& audioPath);
        /**
         * @brief Set volume level
         */
        void SetVolume(float volume);
        /**
         * @brief Set loop state
         */
        void SetLoop(bool loop);
        /**
         * @brief Set play on start flag
         */
        void SetPlayOnStart(bool playOnStart);
        /**
         * @brief Set proximity audio flag
         */
        void SetUseProximity(bool useProximity);
        /**
         * @brief Set proximity radius
         */
        void SetRadius(float radius);
        /**
         * @brief Set faloff gradient
         */
        void SetFalloffGradient(float falloffGradient);
        /**
         * @brief Set audio channel
         */
        void SetChannel(int channel) { m_channel = channel; }
        /**
         * @brief Clear play request flag
         */
        void ClearPlayRequest() { m_playRequested = false; }
        /**
         * @brief Clear stop request flag
         */
        void ClearStopRequest() { m_stopRequested = false; }
        /**
         * @brief Get play on start trigggered flag
         */
        bool GetPlayOnStartTriggered() const { return m_playOnStartTriggered; }
        /**
         * @brief Set play on start triggered flag
         */
        void SetPlayOnStartTriggered(bool triggered) { m_playOnStartTriggered = triggered; }
        /**
         * @brief Get last loop state
         */
        bool GetLastLoopState() const;
        /**
         * @brief Set last loop state
         */
        void SetLastLoopState(bool state);

        /**
         * @brief Get audio instance
         */
        std::shared_ptr<Audio> GetAudio() const { return m_audio; }

    private:
        std::string m_audioPath;
        std::shared_ptr<Audio> m_audio;
        float m_volume = 1.0f;  // 0.0 to 1.0
        bool m_loop = false;
        bool m_playOnStart = false;
        bool m_useProximity = true;  
        float m_radius = 10.0f; 
        float m_falloffGradient = 1.0f;  
        int m_channel = -1; 
        bool m_playOnStartTriggered = false; 
        bool m_playRequested = false;  
        bool m_stopRequested = false; 
        bool m_lastLoopState = false;  
    };
}
