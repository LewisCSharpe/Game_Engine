#pragma once

#include "Component.h"
#include "UITransformComponent.h"
#include <string>
#include <memory>
#include <glm/glm.hpp>

namespace ENGINE
{
    class UIObject;
    class Font;

    /**
     * @brief Text component for UIObjects
     */
    class UITextComponent : public Component
    {
    public:
        UITextComponent();
        virtual ~UITextComponent();

        /**
         * @brief Initialize text component
         */
        virtual void OnStart() override;
        /**
         * @brief Update text component
         */
        virtual void OnUpdate(float deltaTime) override;
        /**
         * @brief Draw text component
         */
        virtual void OnDraw() override;
        /**
         * @brief Cleanup text component
         */
        virtual void OnDestroy() override;

        /**
         * @brief Set text content
         */
        void SetText(const std::string& text);
        /**
         * @brief Get text content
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
         * @brief Set text color
         */
        void SetColor(const glm::vec4& color);
        /**
         * @brief Get text color
         */
        glm::vec4 GetColor() const;

        /**
         * @brief Sync transform from UITransformComponent
         */
        void SyncTransform();

        /**
         * @brief Get cached font instance
         */
        std::shared_ptr<Font> GetCachedFont() const { return m_cachedFont; }
        /**
         * @brief Get render scale
         */
        float GetRenderScale() const { return m_renderScale; }

    private:
        /**
         * @brief Update font cache when fontSize changes
         */
        void UpdateCachedFont();  

        std::string m_text;
        unsigned int m_fontSize;
        std::string m_fontPath;  
        glm::vec4 m_color;
        glm::vec2 m_position;
        glm::vec2 m_size;
        std::shared_ptr<Font> m_cachedFont;  
        unsigned int m_cachedFontSize;  
        std::string m_cachedFontPath;  
        float m_renderScale; 
    };
}
