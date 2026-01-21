#include "GameObject.h"
#include <sstream>

namespace ENGINE
{
    GameObject::GameObject(CoreWeakPtr core, const std::string& name) : m_core(core)
    {
        // Use provided name, or generate default if empty
        if (name.empty())
        {
            // This should not happen if called from Scene::CreateGameObject, but provide fallback
            m_name = "GameObject";
        }
        else
        {
            m_name = name;
        }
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