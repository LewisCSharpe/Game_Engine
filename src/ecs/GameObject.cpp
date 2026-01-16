#include "GameObject.h"
#include <sstream>

namespace ENGINE
{
    static int s_gameObjectCounter = 0;

    GameObject::GameObject(CoreWeakPtr core) : m_core(core)
    {
        // Generate default unique name
        s_gameObjectCounter++;
        std::stringstream ss;
        ss << "GameObject_" << s_gameObjectCounter;
        m_name = ss.str();
    }

    GameObject::~GameObject()
    {
        OnDestroy();
    }

    void GameObject::Start()
    {
        if (m_started) return;

        for (auto& [typeId, component] : m_components)
        {
            component->OnStart();
        }

        m_started = true;
    }

    void GameObject::Update(float deltaTime)
    {
        for (auto& [typeId, component] : m_components)
        {
            if (component->IsAlive())
            {
                component->OnUpdate(deltaTime);
            }
        }
    }

    void GameObject::Draw()
    {
        for (auto& [typeId, component] : m_components)
        {
            if (component->IsAlive())
            {
                component->OnDraw();
            }
        }
    }

    void GameObject::OnDestroy()
    {
        for (auto& [typeId, component] : m_components)
        {
            component->OnDestroy();
        }
        m_components.clear();
    }

    void GameObject::Kill()
    {
        m_alive = false;
    }
}