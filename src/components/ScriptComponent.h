#pragma once

#include "Component.h"
#include <string>
#include <memory>

namespace ENGINE
{
    // Forward Delcartion
    class Script;
    class GameObject;
    class UIObject;

    /**
     * @brief Script component for attaching scripts to GameObjects or UIObjects
     */
    class ScriptComponent : public Component
    {
    public:
        ScriptComponent();
        /**
         * @brief Construct script component with script type name
         */
        ScriptComponent(const std::string& scriptTypeName);
        virtual ~ScriptComponent() = default;

        /**
         * @brief Get script type name
         */
        const std::string& GetScriptTypeName() const { return m_scriptTypeName; }
        /**
         * @brief Set script type name
         */
        void SetScriptTypeName(const std::string& scriptTypeName);

        /**
         * @brief Initialize script component
         */
        virtual void OnStart() override;
        /**
         * @brief Update script component
         */
        virtual void OnUpdate(float deltaTime) override;
        /**
         * @brief Cleanup script component
         */
        virtual void OnDestroy() override;

        /**
         * @brief Clear script instance without calling OnDestroy
         */
        void ClearScriptInstance() { m_scriptInstance.reset(); }
        
        /**
         * @brief Get script instance
         */
        std::shared_ptr<Script> GetScriptInstance() const { return m_scriptInstance; }

    private:
        std::string m_scriptTypeName;
        std::shared_ptr<Script> m_scriptInstance;
        
        /**
         * @brief Create or update script instance when script type name changes
         */
        void UpdateScriptInstance();
    };
}
