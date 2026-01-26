#pragma once

#include "Component.h"
#include "UITransformComponent.h"
#include "GUIButton.h"
#include <string>
#include <functional>
#include <memory>
#include <glm/glm.hpp>

namespace ENGINE
{
    class InputManager;
    class Shader;
    class UIObject;
    class Font;
    class Script;

    /**
     * @brief Button component for UIObjects
     */
    class UIButtonComponent : public Component
    {
    public:
        UIButtonComponent();
        virtual ~UIButtonComponent();

        /**
         * @brief Initialize button component
         */
        virtual void OnStart() override;
        /**
         * @brief Update button component
         */
        virtual void OnUpdate(float deltaTime) override;
        /**
         * @brief Draw button component
         */
        virtual void OnDraw() override;
        /**
         * @brief Cleanup button component
         */
        virtual void OnDestroy() override;

        /**
         * @brief Set button text label
         */
        void SetText(const std::string& text);
        /**
         * @brief Get button text label
         */
        const std::string& GetText() const;

        /**
         * @brief Set font size
         */
        void SetFontSize(unsigned int fontSize);
        /**
         * @brief Get actual font size
         */
        unsigned int GetFontSize() const;
        /**
         * @brief Get stored font size value
         */
        unsigned int GetStoredFontSize() const;

        /**
         * @brief Set font file path
         */
        void SetFontPath(const std::string& fontPath);
        /**
         * @brief Get font file path
         */
        const std::string& GetFontPath() const;

        /**
         * @brief Set click callback function
         */
        void SetOnClick(std::function<void()> callback);
        
        /**
         * @brief Set release callback funcvtion
         */
        void SetOnRelease(std::function<void()> callback);

        /**
         * @brief Set button color
         */
        void SetColor(const glm::vec4& color);
        /**
         * @brief Set hover color
         */
        void SetHoverColor(const glm::vec4& color);
        /**
         * @brief Set pressed color
         */
        void SetPressedColor(const glm::vec4& color);
        /**
         * @brief Get button color
         */
        glm::vec4 GetColor() const;
        /**
         * @brief Get hover color
         */
        glm::vec4 GetHoverColor() const;
        /**
         * @brief Get pressed color
         */
        glm::vec4 GetPressedColor() const;

        /**
         * @brief Set text color
         */
        void SetTextColor(const glm::vec4& color);
        /**
         * @brief Get text color
         */
        glm::vec4 GetTextColor() const;

        /**
         * @brief Check if button is hovered
         */
        bool IsHovered() const;
        /**
         * @brief Check if button is pressed
         */
        bool IsPressed() const;

        /**
         * @brief Get internal GUIButton instance
         */
        std::shared_ptr<GUIButton> GetGUIButton() const { return m_button; }

        /**
         * @brief Sync transform from UITransformComponent to button
         */
        void SyncTransformToButton();

        /**
         * @brief Get cached font instance
         */
        std::shared_ptr<Font> GetCachedFont() const { return m_cachedFont; }
        /**
         * @brief Get render scale
         */
        float GetRenderScale() const { return m_renderScale; }

        /**
         * @brief Get script type name
         */
        const std::string& GetScriptTypeName() const { return m_scriptTypeName; }
        /**
         * @brief Set script type name
         */
        void SetScriptTypeName(const std::string& scriptTypeName);
        
        /**
         * @brief Clear script instance without calling OnDestroy
         */
        void ClearScriptInstance() { m_scriptInstance.reset(); }

    private:
        /**
         * @brief Update font cache when fontSize changes
         */
        void UpdateCachedFont();
        /**
         * @brief Create or update script instance when script type name changes
         */
        void UpdateScriptInstance();

        std::shared_ptr<GUIButton> m_button;
        std::shared_ptr<Font> m_cachedFont;  
        unsigned int m_cachedFontSize;  
        std::string m_fontPath; 
        std::string m_cachedFontPath;  
        float m_renderScale; 
        glm::vec4 m_textColor;  
        
        std::string m_scriptTypeName;
        std::shared_ptr<Script> m_scriptInstance;
    };
}
