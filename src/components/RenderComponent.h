#pragma once

#include "Component.h"
#include "TransformComponent.h"
#include "Texture.h"
#include <memory>
#include <string>
#include <glm/glm.hpp>

namespace ENGINE
{
    // Forward declarations
    class Model;
    class Texture;
    class Shader;

    /**
     * @brief Render component for rendering 3D models with textures and shaders
     */
    class RenderComponent : public Component
    {
    public:
        RenderComponent();
        /**
         * @brief Construct render component with model path
         */
        RenderComponent(const std::string& modelPath);
        /**
         * @brief Construct render component with model and texture paths
         */
        RenderComponent(const std::string& modelPath, const std::string& texturePath);

        /**
         * @brief Initialize render component
         */
        virtual void OnStart() override;
        /**
         * @brief Update render component
         */
        virtual void OnUpdate(float deltaTime) override {}
        /**
         * @brief Draw render component
         */
        virtual void OnDraw() override;
        /**
         * @brief Cleanup render component
         */
        virtual void OnDestroy() override;

        /**
         * @brief Set model from file path
         */
        void SetModel(const std::string& modelPath);
        /**
         * @brief Set texture from file path
         */
        void SetTexture(const std::string& texturePath);
        /**
         * @brief Set render color tint
         */
        void SetColor(const glm::vec4& color);
        /**
         * @brief Set shader instance
         */
        void SetShader(std::shared_ptr<Shader> shader);
        /**
         * @brief Set shader name
         */
        void SetShaderName(std::string shaderName);
        /**
         * @brief Set transparency flag
         */
        void SetTransparent(bool transparent) { m_transparent = transparent; }
        /**
         * @brief Set editor only rendering flag
         */
        void SetEditorOnly(bool editorOnly) { m_editorOnly = editorOnly; }
        /**
         * @brief Enable or disable texture tiling
         */
        void SetTextureTilingEnabled(bool enabled) { m_textureTilingEnabled = enabled; }
        /**
         * @brief Set texture tiling scale
         */
        void SetTextureTilingScale(const glm::vec2& scale) { m_textureTilingScale = scale; }
        /**
         * @brief Enable or disable backface culling
         */
        void SetDisableBackfaceCulling(bool disable) { m_disableBackfaceCulling = disable; }
        /**
         * @brief Set texture filter mode
         */
        void SetTextureFilter(TextureFilter filter) { m_textureFilter = filter; }

        /**
         * @brief Check if component is transparent
         */
        bool IsTransparent() const { return m_transparent; }
        /**
         * @brief Check if component is editor only
         */
        bool IsEditorOnly() const { return m_editorOnly; }
        /**
         * @brief Check if texture tiling is enabled
         */
        bool IsTextureTilingEnabled() const { return m_textureTilingEnabled; }
        /**
         * @brief Check if backface culling is disabled
         */
        bool IsBackfaceCullingDisabled() const { return m_disableBackfaceCulling; }
        /**
         * @brief Get texture tiling scale
         */
        const glm::vec2& GetTextureTilingScale() const { return m_textureTilingScale; }
        /**
         * @brief Get texture filter mode
         */
        TextureFilter GetTextureFilter() const { return m_textureFilter; }
        /**
         * @brief Get model instance
         */
        std::shared_ptr<Model> GetModel() const { return m_model; }
        /**
         * @brief Get texture instance
         */
        std::shared_ptr<Texture> GetTexture() const { return m_texture; }
        /**
         * @brief Get shader instance
         */
        std::shared_ptr<Shader> GetShader() const { return m_shader; }
        /**
         * @brief Get shader name
         */
        std::string GetShaderName() { return m_shaderName; }
        /**
         * @brief Get model file path
         */
        const std::string& GetModelPath() const { return m_modelPath; }
        /**
         * @brief Get texture file path
         */
        const std::string& GetTexturePath() const { return m_texturePath; }

    private:
        std::shared_ptr<Model> m_model;
        std::shared_ptr<Texture> m_texture;
        std::shared_ptr<Shader> m_shader;
        bool m_transparent = false;
        bool m_editorOnly = false;  // if true only render in editor mode
        bool m_disableBackfaceCulling = false;  
        std::string m_shaderName;
        std::string m_modelPath;
        std::string m_texturePath;
        glm::vec4 m_color = glm::vec4(1.0f);
        bool m_textureTilingEnabled = false;
        glm::vec2 m_textureTilingScale = glm::vec2(1.0f, 1.0f);
        TextureFilter m_textureFilter = TextureFilter::Linear;
    };
}