#pragma once

namespace ENGINE
{
    /**
     * @brief Manages game time for animations and shaders
     */
    class TimeManager
    {
    public:
        static TimeManager& GetInstance();

        void Update(float deltaTime);

        float GetTime() const { return m_currentTime; }
        float GetDeltaTime() const { return m_deltaTime; }

        // Get time scaled by speed factor
        float GetScaledTime(float speed) const { return m_currentTime * speed; }

    private:
        TimeManager() = default;

        float m_currentTime = 0.0f;
        float m_deltaTime = 0.0f;
    };
}
