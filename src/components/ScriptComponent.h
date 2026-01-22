#pragma once

#include "Component.h"
#include <string>
#include <memory>

namespace ENGINE
{
    class Script;
    class GameObject;
    class UIObject;

    /**
     * @brief Script component for attaching scripts to GameObjects or UIObjects
     * Executes registered scripts by name
     */
    class ScriptComponent : public Component
    {
    public:
        ScriptComponent();
        ScriptComponent(const std::string& scriptTypeName);
        virtual ~ScriptComponent() = default;

        // Script type management
        const std::string& GetScriptTypeName() const { return m_scriptTypeName; }
        void SetScriptTypeName(const std::string& scriptTypeName);

        // Lifecycle methods
        virtual void OnStart() override;
        virtual void OnUpdate(float deltaTime) override;
        virtual void OnDestroy() override;

        // Clear script instance without calling OnDestroy (for DLL unloading)
        void ClearScriptInstance() { m_scriptInstance.reset(); }
        
        // Get script instance (for physics system callbacks)
        std::shared_ptr<Script> GetScriptInstance() const { return m_scriptInstance; }

    private:
        std::string m_scriptTypeName;
        std::shared_ptr<Script> m_scriptInstance;
        
        // Create or update script instance when script type name changes
        void UpdateScriptInstance();
    };
}
