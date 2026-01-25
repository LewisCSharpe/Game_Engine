#include "GameObject.h"
#include <sstream>
#include <algorithm>

namespace ENGINE
{
    GameObject::GameObject(CoreWeakPtr core, const std::string& name) : m_core(core)
    {
        // Use provided name, or generate default if empty
        m_name = name;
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
        // Recursively destroy all children first
        std::vector<GameObjectPtr> childrenCopy = m_children;
        for (auto& child : childrenCopy)
        {
            if (child && child->IsAlive())
            {
                child->SetParent(nullptr);  // unparent before destroying
                child->OnDestroy();
                child->Kill();
            }
        }
        m_children.clear();
        m_parent.reset();
        
        // dstroy all components
        for (auto& [typeId, component] : m_components)
        {
            component->OnDestroy();
        }
        m_components.clear();
    }

    void GameObject::Kill()
    {
        if (!m_alive) return;
        
        m_alive = false;
        
        if (auto parent = m_parent.lock())
        {
            try
            {
                parent->RemoveChild(shared_from_this());
            }
            catch (const std::exception& e)
            {
                std::cerr << "Error notifying parent of child deletion: " << e.what() << std::endl;
            }
        }
        
        // recursively kill all children
        std::vector<GameObjectPtr> childrenCopy = m_children;
        for (auto& child : childrenCopy)
        {
            if (child && child->IsAlive())
            {
                child->Kill();
            }
        }
        m_children.clear();
    }

    void GameObject::SetParent(GameObjectPtr parent)
    {
        // prevent invalid parenting
        if (parent.get() == this || (parent && IsChildOf(parent)))
        {
            return;
        }

        auto oldParent = m_parent.lock();
        if (oldParent)
        {
            try
            {
                oldParent->RemoveChild(shared_from_this());
            }
            catch (const std::exception& e)
            {
                std::cerr << "Error removing child from old parent: " << e.what() << std::endl;
                return;
            }
        }

        // set new parent
        m_parent = parent;

        // add to new parents children list
        if (parent)
        {
            // Check if already a child
            bool alreadyChild = std::any_of(parent->m_children.begin(), parent->m_children.end(),
                [this](const GameObjectPtr& child) { return child.get() == this; });

            if (!alreadyChild)
            {
                try
                {
                    parent->m_children.push_back(shared_from_this());
                }
                catch (const std::exception& e)
                {
                    std::cerr << "Error adding child to parent: " << e.what() << std::endl;
                    m_parent = oldParent;  // revert to old parent on error
                }
            }
        }
    }

    void GameObject::RemoveChild(GameObjectPtr child)
    {
        if (!child) return;

        m_children.erase(
            std::remove_if(m_children.begin(), m_children.end(),
                [child](const GameObjectPtr& ptr) 
                { 
                    return ptr.get() == child.get() || !ptr || !ptr->IsAlive();
                }),
            m_children.end()
        );
    }

    bool GameObject::IsChildOf(GameObjectPtr potentialParent) const
    {
        if (!potentialParent) return false;

        auto current = m_parent.lock();
        while (current)
        {
            if (current.get() == potentialParent.get()) return true;
            current = current->GetParent();
        }
        return false;
    }

    int GameObject::GetDepth() const
    {
        int depth = 0;
        auto current = m_parent.lock();
        while (current)
        {
            depth++;
            current = current->GetParent();
        }
        return depth;
    }
}