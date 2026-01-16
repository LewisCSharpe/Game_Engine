#pragma once

#include "Component.h"
#include <string>

namespace ENGINE
{
    /**
     * @brief Script component for attaching scripts to GameObjects
     * Stores script type name - actual script execution will be implemented later
     */
    class ScriptComponent : public Component
    {
    public:
        ScriptComponent();
        ScriptComponent(const std::string& scriptTypeName);
        virtual ~ScriptComponent() = default;

        // Script type management
        const std::string& GetScriptTypeName() const { return m_scriptTypeName; }
        void SetScriptTypeName(const std::string& scriptTypeName) { m_scriptTypeName = scriptTypeName; }

        // Lifecycle methods
        virtual void OnUpdate(float deltaTime) override;

    private:
        std::string m_scriptTypeName;
    };
}
