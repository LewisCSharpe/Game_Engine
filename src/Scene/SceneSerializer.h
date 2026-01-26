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
     * @brief Serializes and deserializes scenes to / from JSON .scene files
     */
    class SceneSerializer
    {
    public:
        /**
         * @brief Serialize scene to JSON file
         */
        static bool SerializeScene(ScenePtr scene, const std::string& filepath);

        /**
         * @brief Deserialize scene from JSON file
         */
        static ScenePtr DeserializeScene(const std::string& filepath, CoreWeakPtr core);
        
        /**
         * @brief Populate existing scene from JSON file
         */
        static bool PopulateSceneFromFile(ScenePtr scene, const std::string& filepath);

    private:
        /**
         * @brief Write GameObject to JSON
         */
        static std::string WriteGameObject(GameObjectPtr gameObject);
        /**
         * @brief Write UIObject to JSON
         */
        static std::string WriteUIObject(UIObjectPtr uiObject);
        /**
         * @brief Write transform component to JSON
         */
        static std::string WriteTransformComponent(std::shared_ptr<TransformComponent> transform);
        /**
         * @brief Write render component to JSON
         */
        static std::string WriteRenderComponent(std::shared_ptr<RenderComponent> render);
        /**
         * @brief Write camera component to JSON
         */
        static std::string WriteCameraComponent(std::shared_ptr<CameraComponent> camera);
        /**
         * @brief Write script component to JSON
         */
        static std::string WriteScriptComponent(std::shared_ptr<ScriptComponent> script);
        /**
         * @brief Write shader uniform component to JSON
         */
        static std::string WriteShaderUniformComponent(std::shared_ptr<ShaderUniformComponent> uniforms);
        /**
         * @brief Write box collider component to JSON
         */
        static std::string WriteBoxColliderComponent(std::shared_ptr<BoxColliderComponent> boxCollider);
        /**
         * @brief Write rigidbody component to JSON
         */
        static std::string WriteRigidbodyComponent(std::shared_ptr<RigidbodyComponent> rigidbody);
        /**
         * @brief Write point light component to JSON
         */
        static std::string WritePointLightComponent(std::shared_ptr<PointLightComponent> pointLight);
        /**
         * @brief Write UI transform component to JSON
         */
        static std::string WriteUITransformComponent(std::shared_ptr<UITransformComponent> transform);
        /**
         * @brief Write UI button component to JSON
         */
        static std::string WriteUIButtonComponent(std::shared_ptr<UIButtonComponent> button);
        /**
         * @brief Write UI text component to JSON
         */
        static std::string WriteUITextComponent(std::shared_ptr<UITextComponent> text);
        /**
         * @brief Write audio source component to JSON
         */
        static std::string WriteAudioSourceComponent(std::shared_ptr<AudioSourceComponent> audioSource);
        /**
         * @brief Write audio listener component to JSON
         */
        static std::string WriteAudioListenerComponent(std::shared_ptr<AudioListenerComponent> audioListener);
        /**
         * @brief Write vec3 to JSON
         */
        static std::string WriteVec3(const glm::vec3& vec);
        /**
         * @brief Write vec2 to JSON
         */
        static std::string WriteVec2(const glm::vec2& vec);
        /**
         * @brief Write vec4 to JSON
         */
        static std::string WriteVec4(const glm::vec4& vec);
        /**
         * @brief Escape string for JSON
         */
        static std::string EscapeString(const std::string& str);
        /**
         * @brief Convert full path to relative path from assets folder
         */
        static std::string ConvertToRelativeAssetPath(const std::string& path);

        /**
         * @brief Parse scene from JSON
         */
        static bool ParseScene(const std::string& json, ScenePtr scene, CoreWeakPtr core);
        /**
         * @brief Parse GameObject from JSON
         */
        static GameObjectPtr ParseGameObject(const std::string& jsonObj, ScenePtr scene, CoreWeakPtr core, std::string& outParentName);
        /**
         * @brief Parse UIObject from JSON
         */
        static bool ParseUIObject(const std::string& jsonObj, ScenePtr scene, CoreWeakPtr core);
        /**
         * @brief Parse transform component from JSON
         */
        static void ParseTransformComponent(const std::string& componentJson, GameObjectPtr gameObject, bool willHaveRigidbody);
        /**
         * @brief Parse component from JSON
         */
        static void ParseComponent(const std::string& componentType, const std::string& componentJson, GameObjectPtr gameObject);
        /**
         * @brief Parse UI component from JSON
         */
        static void ParseUIComponent(const std::string& componentType, const std::string& componentJson, UIObjectPtr uiObject);
        /**
         * @brief Parse vec3 from JSON
         */
        static glm::vec3 ParseVec3(const std::string& json);
        /**
         * @brief Parse vec2 from JSON
         */
        static glm::vec2 ParseVec2(const std::string& json);
        /**
         * @brief Parse vec4 from JSON
         */
        static glm::vec4 ParseVec4(const std::string& json);
        /**
         * @brief Extract string value from JSON
         */
        static std::string ExtractStringValue(const std::string& json, const std::string& key);
        /**
         * @brief Extract array value from JSON
         */
        static std::string ExtractArrayValue(const std::string& json, const std::string& key);
        /**
         * @brief Extract float value from JSON
         */
        static float ExtractFloatValue(const std::string& json, const std::string& key, float defaultValue = 0.0f);
        /**
         * @brief Extract int value from JSON
         */
        static int ExtractIntValue(const std::string& json, const std::string& key, int defaultValue = 0);
        /**
         * @brief Extract bool value from JSON
         */
        static bool ExtractBoolValue(const std::string& json, const std::string& key, bool defaultValue = false);
    };
}
