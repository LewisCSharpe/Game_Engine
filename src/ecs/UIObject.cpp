#include "UIObject.h"
#include <sstream>

namespace ENGINE
{
    UIObject::UIObject(CoreWeakPtr core) : m_core(core)
    {
        static int s_uiObjectCounter = 0; // Static counter for unique IDs
        s_uiObjectCounter++;
        std::stringstream ss;
        ss << "UIObject_" << s_uiObjectCounter;
        m_name = ss.str();
    }

    UIObject::~UIObject()
    {
        OnDestroy();
    }

    void UIObject::Start()
    {
        if (m_started) return;

        for (auto& [typeId, component] : m_components)
        {
            component->OnStart();
        }

        m_started = true;
    }

    void UIObject::Update(float deltaTime)
    {
        for (auto& [typeId, component] : m_components)
        {
            if (component->IsAlive())
            {
                component->OnUpdate(deltaTime);
            }
        }
    }

    void UIObject::Draw()
    {
        for (auto& [typeId, component] : m_components)
        {
            if (component->IsAlive())
            {
                component->OnDraw();
            }
        }
    }

    void UIObject::OnDestroy()
    {
        for (auto& [typeId, component] : m_components)
        {
            component->OnDestroy();
        }
        m_components.clear();
    }

    void UIObject::Kill()
    {
        m_alive = false;
    }
}
