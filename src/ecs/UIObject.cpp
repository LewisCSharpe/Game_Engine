#include "UIObject.h"
#include <sstream>

namespace ENGINE
{
    UIObject::UIObject(CoreWeakPtr core, const std::string& name) : m_core(core)
    {
        // Use provided name, or generate default if empty
        if (name.empty())
        {
            // This should not happen if called from Scene::CreateUIObject, but provide fallback
            m_name = "UIObject";
        }
        else
        {
            m_name = name;
        }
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
