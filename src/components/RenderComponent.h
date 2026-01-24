#pragma once

#include "Component.h"
#include "TransformComponent.h"
#include "Texture.h"
#include <memory>
#include <string>
#include <glm/glm.hpp>

namespace ENGINE
{
    // Forward declarations (your existing classes)
    class Model;
    class Texture;
    class Shader;

    /**
     * @brief Render component for rendering 3D models
     */
    class RenderComponent : public Component
    {
    public:
        RenderComponent();
        RenderComponent(const std::string& modelPath);
        RenderComponent(const std::string& modelPath, const std::string& texturePath);

        virtual void OnStart() override;
        virtual void OnUpdate(float deltaTime) override {}
        virtual void OnDraw() override;
        virtual void OnDestroy() override;

        // Setters
        void SetModel(const std::string& modelPath);
        void SetTexture(const std::string& texturePath);
        void SetColor(const glm::vec4& color);
        void SetShader(std::shared_ptr<Shader> shader);
        void SetShaderName(std::string shaderName);
        void SetTransparent(bool transparent) { m_transparent = transparent; }
        void SetEditorOnly(bool editorOnly) { m_editorOnly = editorOnly; }
        void SetTextureTilingEnabled(bool enabled) { m_textureTilingEnabled = enabled; }
        void SetTextureTilingScale(const glm::vec2& scale) { m_textureTilingScale = scale; }
        void SetDisableBackfaceCulling(bool disable) { m_disableBackfaceCulling = disable; }
        void SetTextureFilter(TextureFilter filter) { m_textureFilter = filter; }

        // Getters
        bool IsTransparent() const { return m_transparent; }
        bool IsEditorOnly() const { return m_editorOnly; }
        bool IsTextureTilingEnabled() const { return m_textureTilingEnabled; }
        bool IsBackfaceCullingDisabled() const { return m_disableBackfaceCulling; }
        const glm::vec2& GetTextureTilingScale() const { return m_textureTilingScale; }
        TextureFilter GetTextureFilter() const { return m_textureFilter; }
        std::shared_ptr<Model> GetModel() const { return m_model; }
        std::shared_ptr<Texture> GetTexture() const { return m_texture; }
        std::shared_ptr<Shader> GetShader() const { return m_shader; }
        std::string GetShaderName() { return m_shaderName; }
        const std::string& GetModelPath() const { return m_modelPath; }
        const std::string& GetTexturePath() const { return m_texturePath; }

    private:
        std::shared_ptr<Model> m_model;
        std::shared_ptr<Texture> m_texture;
        std::shared_ptr<Shader> m_shader;
        bool m_transparent = false;
        bool m_editorOnly = false;  // If true, only render in editor mode
        bool m_disableBackfaceCulling = false;  // If true, disable backface culling for this object
        std::string m_shaderName;
        std::string m_modelPath;
        std::string m_texturePath;
        glm::vec4 m_color = glm::vec4(1.0f);
        bool m_textureTilingEnabled = false;
        glm::vec2 m_textureTilingScale = glm::vec2(1.0f, 1.0f);
        TextureFilter m_textureFilter = TextureFilter::Linear;
    };
}