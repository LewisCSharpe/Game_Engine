// TimeManager.cpp
#include "TimeManager.h"

namespace ENGINE
{
    TimeManager& TimeManager::GetInstance()
    {
        static TimeManager instance;
        return instance;
    }

    void TimeManager::Update(float deltaTime)
    {
        m_deltaTime = deltaTime;
        m_currentTime += deltaTime;
    }
}