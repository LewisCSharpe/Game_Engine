#pragma once

#include "Core.h"
#include "Scene.h"
#include <string>
#include <memory>
#include <glm/glm.hpp>

namespace ENGINE
{
    // Forward declarations
    class GameObject;
    class UIObject;
    class Component;
    class TransformComponent;
    class RenderComponent;
    class CameraComponent;
    class ScriptComponent;
    class ShaderUniformComponent;
    class BoxColliderComponent;
    class RigidbodyComponent;
    class PointLightComponent;
    class UITransformComponent;
    class UIButtonComponent;
    class UITextComponent;
    class AudioSourceComponent;
    class AudioListenerComponent;
    /**
     * @brief Serializes and deserializes scenes to/from JSON .scene files
     */
    class SceneSerializer
    {
    public:
        // Serialize scene to JSON file
        static bool SerializeScene(ScenePtr scene, const std::string& filepath);

        // Deserialize scene from JSON file (creates EditorScene)
        static ScenePtr DeserializeScene(const std::string& filepath, CoreWeakPtr core);
        
        // Populate an existing scene from JSON file
        static bool PopulateSceneFromFile(ScenePtr scene, const std::string& filepath);

    private:
        // Helper methods for JSON writing
        static std::string WriteGameObject(GameObjectPtr gameObject);
        static std::string WriteUIObject(UIObjectPtr uiObject);
        static std::string WriteComponent(ComponentPtr component);
        static std::string WriteTransformComponent(std::shared_ptr<TransformComponent> transform);
        static std::string WriteRenderComponent(std::shared_ptr<RenderComponent> render);
        static std::string WriteCameraComponent(std::shared_ptr<CameraComponent> camera);
        static std::string WriteScriptComponent(std::shared_ptr<ScriptComponent> script);
        static std::string WriteShaderUniformComponent(std::shared_ptr<ShaderUniformComponent> uniforms);
        static std::string WriteBoxColliderComponent(std::shared_ptr<BoxColliderComponent> boxCollider);
        static std::string WriteRigidbodyComponent(std::shared_ptr<RigidbodyComponent> rigidbody);
        static std::string WritePointLightComponent(std::shared_ptr<PointLightComponent> pointLight);
        static std::string WriteUITransformComponent(std::shared_ptr<UITransformComponent> transform);
        static std::string WriteUIButtonComponent(std::shared_ptr<UIButtonComponent> button);
        static std::string WriteUITextComponent(std::shared_ptr<UITextComponent> text);
        static std::string WriteAudioSourceComponent(std::shared_ptr<AudioSourceComponent> audioSource);
        static std::string WriteAudioListenerComponent(std::shared_ptr<AudioListenerComponent> audioListener);
        static std::string WriteVec3(const glm::vec3& vec);
        static std::string WriteVec2(const glm::vec2& vec);
        static std::string WriteVec4(const glm::vec4& vec);
        static std::string EscapeString(const std::string& str);

        // Helper methods for JSON parsing
        static bool ParseScene(const std::string& json, ScenePtr scene, CoreWeakPtr core);
        static GameObjectPtr ParseGameObject(const std::string& jsonObj, ScenePtr scene, CoreWeakPtr core, std::string& outParentName);
        static bool ParseUIObject(const std::string& jsonObj, ScenePtr scene, CoreWeakPtr core);
        static void ParseTransformComponent(const std::string& componentJson, GameObjectPtr gameObject, bool willHaveRigidbody);
        static void ParseComponent(const std::string& componentType, const std::string& componentJson, GameObjectPtr gameObject);
        static void ParseUIComponent(const std::string& componentType, const std::string& componentJson, UIObjectPtr uiObject);
        static glm::vec3 ParseVec3(const std::string& json);
        static glm::vec2 ParseVec2(const std::string& json);
        static glm::vec4 ParseVec4(const std::string& json);
        static std::string ExtractStringValue(const std::string& json, const std::string& key);
        static std::string ExtractArrayValue(const std::string& json, const std::string& key);
        static float ExtractFloatValue(const std::string& json, const std::string& key, float defaultValue = 0.0f);
        static int ExtractIntValue(const std::string& json, const std::string& key, int defaultValue = 0);
        static bool ExtractBoolValue(const std::string& json, const std::string& key, bool defaultValue = false);
    };
}
