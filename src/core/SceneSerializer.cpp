#include "SceneSerializer.h"
#include "EditorScene.h"
#include "EditorSystem.h"
#include "UISystem.h"
#include "GameObject.h"
#include "UIObject.h"
#include "TransformComponent.h"
#include "RenderComponent.h"
#include "CameraComponent.h"
#include "ScriptComponent.h"
#include "ShaderUniformComponent.h"
#include "BoxColliderComponent.h"
#include "RigidbodyComponent.h"
#include "PointLightComponent.h"
#include "AudioSourceComponent.h"
#include "AudioListenerComponent.h"
#include "UITransformComponent.h"
#include "UIButtonComponent.h"
#include "UITextComponent.h"
#include "ResourceManager.h"
#include "WindowSystem.h"
#include "RenderSystem.h"
#include "PostProcessingSystem.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <algorithm>
#include <regex>
#include <filesystem>
#include <unordered_map>
#include <glm/glm.hpp>

namespace ENGINE
{
    bool SceneSerializer::SerializeScene(ScenePtr scene, const std::string& filepath)
    {
        if (!scene)
        {
            std::cerr << "SceneSerializer: Scene is null" << std::endl;
            return false;
        }

        // Resolve the file path using ResourceManager
        auto& resourceManager = ResourceManager::GetInstance();
        std::string resolvedPath = resourceManager.ResolvePath(filepath);
        
        // Ensure the directory exists
        std::filesystem::path pathObj(resolvedPath);
        std::filesystem::path dir = pathObj.parent_path();
        if (!dir.empty() && !std::filesystem::exists(dir))
        {
            std::filesystem::create_directories(dir);
        }
        
        std::ofstream file(resolvedPath);
        if (!file.is_open())
        {
            std::cerr << "SceneSerializer: Failed to open file for writing: " << filepath << " (resolved to: " << resolvedPath << ")" << std::endl;
            return false;
        }

        // Write JSON header
        file << "{\n";
        file << "  \"version\": \"1.0\",\n";
        file << "  \"gameObjects\": [\n";

        // Write GameObjects
        const auto& gameObjects = scene->GetGameObjects();
        bool firstGameObject = true;
        for (const auto& gameObject : gameObjects)
        {
            if (!gameObject || !gameObject->IsAlive())
                continue;

            if (!firstGameObject)
                file << ",\n";
            firstGameObject = false;

            file << WriteGameObject(gameObject);
        }

        file << "\n  ],\n";
        file << "  \"uiObjects\": [\n";

        // Write UIObjects
        const auto& uiObjects = scene->GetUIObjects();
        bool firstUIObject = true;
        for (const auto& uiObject : uiObjects)
        {
            if (!uiObject || !uiObject->IsAlive())
                continue;

            if (!firstUIObject)
                file << ",\n";
            firstUIObject = false;

            file << WriteUIObject(uiObject);
        }

        file << "\n  ],\n";
        
        // Write post-processing settings
        file << "  \"postProcessing\": {\n";
        auto core = scene->GetWeakCore().lock();
        if (core)
        {
            auto postProcessingSystem = core->GetPostProcessingSystem();
            if (postProcessingSystem)
            {
                file << "    \"enabled\": " << (postProcessingSystem->IsEnabled() ? "true" : "false") << ",\n";
                std::string shaderName = postProcessingSystem->GetPostProcessingShaderName();
                file << "    \"shader\": \"" << EscapeString(shaderName) << "\",\n";
                file << "    \"parameters\": {\n";
                
                // Only save the valid parameters: blurPasses, blurDistance, and gamma
                float blurPasses = postProcessingSystem->GetParameter("blurPasses");
                float blurDistance = postProcessingSystem->GetParameter("blurDistance");
                float gamma = postProcessingSystem->GetParameter("gamma");
                
                file << "      \"blurPasses\": " << blurPasses;
                file << ",\n      \"blurDistance\": " << blurDistance;
                file << ",\n      \"gamma\": " << gamma;
                file << "\n    }\n";
            }
            else
            {
                file << "    \"enabled\": false,\n";
                file << "    \"shader\": \"\",\n";
                file << "    \"parameters\": {}\n";
            }
        }
        else
        {
            file << "    \"enabled\": false,\n";
            file << "    \"shader\": \"\",\n";
            file << "    \"parameters\": {}\n";
        }
        file << "  },\n";
        
        // Write shadow settings
        file << "  \"shadowSettings\": {\n";
        if (core)
        {
            auto renderSystem = core->GetRenderSystem();
            if (renderSystem)
            {
                file << "    \"enabled\": " << (renderSystem->IsShadowEnabled() ? "true" : "false") << ",\n";
                file << "    \"resolution\": " << renderSystem->GetShadowResolution() << "\n";
            }
            else
            {
                file << "    \"enabled\": false,\n";
                file << "    \"resolution\": 2048\n";
            }
        }
        else
        {
            file << "    \"enabled\": false,\n";
            file << "    \"resolution\": 2048\n";
        }
        file << "  },\n";
        
        // Write background color
        glm::vec4 backgroundColor = scene->GetBackgroundColor();
        file << "  \"backgroundColor\": " << WriteVec4(backgroundColor) << "\n";
        file << "}\n";

        file.close();
        return true;
    }

    ScenePtr SceneSerializer::DeserializeScene(const std::string& filepath, CoreWeakPtr core)
    {
        // Create EditorScene with the filepath
        // Don't populate it here - let EditorScene::Setup() do it after SetActiveScene()
        // This prevents GameObjects from being cleared when SetActiveScene() clears Core's GameObjects
        auto scene = std::make_shared<EditorScene>(core, filepath);
        return scene;
    }

    bool SceneSerializer::PopulateSceneFromFile(ScenePtr scene, const std::string& filepath)
    {
        if (!scene)
        {
            std::cerr << "SceneSerializer: Scene is null" << std::endl;
            return false;
        }

        // Resolve the file path using ResourceManager
        auto& resourceManager = ResourceManager::GetInstance();
        std::string resolvedPath = resourceManager.ResolvePath(filepath);
        
        std::ifstream file(resolvedPath);
        if (!file.is_open())
        {
            std::cerr << "SceneSerializer: Failed to open file for reading: " << filepath << " (resolved to: " << resolvedPath << ")" << std::endl;
            return false;
        }

        std::stringstream buffer;
        buffer << file.rdbuf();
        std::string json = buffer.str();
        file.close();

        if (json.empty())
        {
            std::cerr << "SceneSerializer: Scene file is empty: " << filepath << std::endl;
            return false;
        }

        if (!ParseScene(json, scene, scene->GetWeakCore()))
        {
            std::cerr << "SceneSerializer: Failed to parse scene file" << std::endl;
            return false;
        }

        return true;
    }

    std::string SceneSerializer::WriteGameObject(GameObjectPtr gameObject)
    {
        std::stringstream ss;
        ss << "    {\n";
        ss << "      \"name\": \"" << EscapeString(gameObject->GetName()) << "\",\n";
        
        if (auto parent = gameObject->GetParent())
        {
            ss << "      \"parent\": \"" << EscapeString(parent->GetName()) << "\",\n";
        }
        
        ss << "      \"components\": {\n";

        bool firstComponent = true;

        // TransformComponent
        auto transform = gameObject->GetComponent<TransformComponent>();
        if (transform)
        {
            if (!firstComponent) ss << ",\n";
            firstComponent = false;
            ss << WriteTransformComponent(transform);
        }

        // RenderComponent
        auto render = gameObject->GetComponent<RenderComponent>();
        if (render)
        {
            if (!firstComponent) ss << ",\n";
            firstComponent = false;
            ss << WriteRenderComponent(render);
        }

        // CameraComponent
        auto camera = gameObject->GetComponent<CameraComponent>();
        if (camera)
        {
            if (!firstComponent) ss << ",\n";
            firstComponent = false;
            ss << WriteCameraComponent(camera);
        }

        // ScriptComponent
        auto script = gameObject->GetComponent<ScriptComponent>();
        if (script)
        {
            if (!firstComponent) ss << ",\n";
            firstComponent = false;
            ss << WriteScriptComponent(script);
        }

        // ShaderUniformComponent
        auto uniforms = gameObject->GetComponent<ShaderUniformComponent>();
        if (uniforms)
        {
            if (!firstComponent) ss << ",\n";
            firstComponent = false;
            ss << WriteShaderUniformComponent(uniforms);
        }

        // BoxColliderComponent
        auto boxCollider = gameObject->GetComponent<BoxColliderComponent>();
        if (boxCollider)
        {
            if (!firstComponent) ss << ",\n";
            firstComponent = false;
            ss << WriteBoxColliderComponent(boxCollider);
        }

        // RigidbodyComponent
        auto rigidbody = gameObject->GetComponent<RigidbodyComponent>();
        if (rigidbody)
        {
            if (!firstComponent) ss << ",\n";
            firstComponent = false;
            ss << WriteRigidbodyComponent(rigidbody);
        }

        // PointLightComponent
        auto pointLight = gameObject->GetComponent<PointLightComponent>();
        if (pointLight)
        {
            if (!firstComponent) ss << ",\n";
            firstComponent = false;
            ss << WritePointLightComponent(pointLight);
        }

        // AudioSourceComponent
        auto audioSource = gameObject->GetComponent<AudioSourceComponent>();
        if (audioSource)
        {
            if (!firstComponent) ss << ",\n";
            firstComponent = false;
            ss << WriteAudioSourceComponent(audioSource);
        }

        // AudioListenerComponent
        auto audioListener = gameObject->GetComponent<AudioListenerComponent>();
        if (audioListener)
        {
            if (!firstComponent) ss << ",\n";
            firstComponent = false;
            ss << WriteAudioListenerComponent(audioListener);
        }

        ss << "\n      }\n";
        ss << "    }";
        return ss.str();
    }

    std::string SceneSerializer::WriteUIObject(UIObjectPtr uiObject)
    {
        std::stringstream ss;
        ss << "    {\n";
        // Save the actual UIObject name instead of hardcoding "UIObject"
        ss << "      \"name\": \"" << EscapeString(uiObject->GetName()) << "\",\n";
        ss << "      \"components\": {\n";

        bool firstComponent = true;

        // UITransformComponent
        auto transform = uiObject->GetComponent<UITransformComponent>();
        if (transform)
        {
            if (!firstComponent) ss << ",\n";
            firstComponent = false;
            ss << WriteUITransformComponent(transform);
        }

        // UIButtonComponent
        auto button = uiObject->GetComponent<UIButtonComponent>();
        if (button)
        {
            if (!firstComponent) ss << ",\n";
            firstComponent = false;
            ss << WriteUIButtonComponent(button);
        }

        // UITextComponent
        auto text = uiObject->GetComponent<UITextComponent>();
        if (text)
        {
            if (!firstComponent) ss << ",\n";
            firstComponent = false;
            ss << WriteUITextComponent(text);
        }

        // ScriptComponent
        auto script = uiObject->GetComponent<ScriptComponent>();
        if (script)
        {
            if (!firstComponent) ss << ",\n";
            firstComponent = false;
            ss << WriteScriptComponent(script);
        }

        ss << "\n      }\n";
        ss << "    }";
        return ss.str();
    }

    std::string SceneSerializer::WriteTransformComponent(std::shared_ptr<TransformComponent> transform)
    {
        std::stringstream ss;
        ss << "        \"TransformComponent\": {\n";
        ss << "          \"position\": " << WriteVec3(transform->GetPosition()) << ",\n";
        ss << "          \"rotation\": " << WriteVec3(transform->GetRotation()) << ",\n";
        ss << "          \"scale\": " << WriteVec3(transform->GetScale()) << "\n";
        ss << "        }";
        return ss.str();
    }

    std::string SceneSerializer::WriteRenderComponent(std::shared_ptr<RenderComponent> render)
    {
        std::stringstream ss;
        ss << "        \"RenderComponent\": {\n";
        ss << "          \"model\": \"" << EscapeString(render->GetModelPath()) << "\",\n";
        ss << "          \"texture\": \"" << EscapeString(render->GetTexturePath()) << "\",\n";
        ss << "          \"shader\": \"" << EscapeString(render->GetShaderName()) << "\",\n";
        ss << "          \"textureFilter\": \"" << (render->GetTextureFilter() == TextureFilter::Nearest ? "Nearest" : "Linear") << "\",\n";
        ss << "          \"textureTilingEnabled\": " << (render->IsTextureTilingEnabled() ? "true" : "false") << ",\n";
        ss << "          \"textureTilingScale\": " << WriteVec2(render->GetTextureTilingScale()) << ",\n";
        ss << "          \"disableBackfaceCulling\": " << (render->IsBackfaceCullingDisabled() ? "true" : "false") << "\n";
        ss << "        }";
        return ss.str();
    }

    std::string SceneSerializer::WriteCameraComponent(std::shared_ptr<CameraComponent> camera)
    {
        std::stringstream ss;
        ss << "        \"CameraComponent\": {\n";
        ss << "          \"fov\": " << camera->GetFOV() << ",\n";
        ss << "          \"near\": " << camera->GetNearPlane() << ",\n";
        ss << "          \"far\": " << camera->GetFarPlane() << "\n";
        ss << "        }";
        return ss.str();
    }

    std::string SceneSerializer::WriteScriptComponent(std::shared_ptr<ScriptComponent> script)
    {
        std::stringstream ss;
        ss << "        \"ScriptComponent\": {\n";
        ss << "          \"scriptType\": \"" << EscapeString(script->GetScriptTypeName()) << "\"\n";
        ss << "        }";
        return ss.str();
    }

    std::string SceneSerializer::WriteBoxColliderComponent(std::shared_ptr<BoxColliderComponent> boxCollider)
    {
        std::stringstream ss;
        ss << "        \"BoxColliderComponent\": {\n";
        ss << "          \"centerOffset\": " << WriteVec3(boxCollider->GetCenterOffset()) << ",\n";
        ss << "          \"halfExtents\": " << WriteVec3(boxCollider->GetHalfExtents()) << ",\n";
        ss << "          \"isTrigger\": " << (boxCollider->IsTrigger() ? "true" : "false") << "\n";
        ss << "        }";
        return ss.str();
    }

    std::string SceneSerializer::WriteRigidbodyComponent(std::shared_ptr<RigidbodyComponent> rigidbody)
    {
        std::stringstream ss;
        ss << "        \"RigidbodyComponent\": {\n";
        ss << "          \"mass\": " << rigidbody->GetMass() << ",\n";
        ss << "          \"useGravity\": " << (rigidbody->GetUseGravity() ? "true" : "false") << ",\n";
        ss << "          \"initialVelocity\": " << WriteVec3(rigidbody->GetInitialVelocity()) << ",\n";
        ss << "          \"restitution\": " << rigidbody->GetRestitution() << ",\n";
        ss << "          \"friction\": " << rigidbody->GetFriction() << "\n";
        ss << "        }";
        return ss.str();
    }

    std::string SceneSerializer::WritePointLightComponent(std::shared_ptr<PointLightComponent> pointLight)
    {
        std::stringstream ss;
        ss << "        \"PointLightComponent\": {\n";
        ss << "          \"color\": " << WriteVec3(pointLight->GetColor()) << ",\n";
        ss << "          \"diffuseAmount\": " << pointLight->GetDiffuseAmount() << ",\n";
        ss << "          \"specularAmount\": " << pointLight->GetSpecularAmount() << ",\n";
        ss << "          \"intensity\": " << pointLight->GetIntensity() << ",\n";
        ss << "          \"range\": " << pointLight->GetRange() << "\n";
        ss << "        }";
        return ss.str();
    }

    std::string SceneSerializer::WriteAudioSourceComponent(std::shared_ptr<AudioSourceComponent> audioSource)
    {
        std::stringstream ss;
        ss << "        \"AudioSourceComponent\": {\n";
        ss << "          \"audioPath\": \"" << EscapeString(audioSource->GetAudioPath()) << "\",\n";
        ss << "          \"volume\": " << audioSource->GetVolume() << ",\n";
        ss << "          \"loop\": " << (audioSource->GetLoop() ? "true" : "false") << ",\n";
        ss << "          \"playOnStart\": " << (audioSource->GetPlayOnStart() ? "true" : "false") << ",\n";
        ss << "          \"useProximity\": " << (audioSource->GetUseProximity() ? "true" : "false") << ",\n";
        ss << "          \"radius\": " << audioSource->GetRadius() << ",\n";
        ss << "          \"falloffGradient\": " << audioSource->GetFalloffGradient() << "\n";
        ss << "        }";
        return ss.str();
    }

    std::string SceneSerializer::WriteAudioListenerComponent(std::shared_ptr<AudioListenerComponent> audioListener)
    {
        std::stringstream ss;
        ss << "        \"AudioListenerComponent\": {}";
        return ss.str();
    }

    std::string SceneSerializer::WriteShaderUniformComponent(std::shared_ptr<ShaderUniformComponent> uniforms)
    {
        std::stringstream ss;
        ss << "        \"ShaderUniformComponent\": {\n";
        ss << "          \"shaderName\": \"" << EscapeString(uniforms->GetShaderName()) << "\"\n";
        ss << "        }";
        return ss.str();
    }

    std::string SceneSerializer::WriteUITransformComponent(std::shared_ptr<UITransformComponent> transform)
    {
        std::stringstream ss;
        // Position is calculated from anchor + offset, so we don't need to save it
        // Save size and anchor information only
        ss << "        \"UITransformComponent\": {\n";
        ss << "          \"size\": " << WriteVec2(transform->GetSize()) << ",\n";
        
        // Write anchor information (required for positioning)
        auto anchor = transform->GetAnchor();
        const char* anchorNames[] = {
            "TopLeft", "TopCenter", "TopRight",
            "LeftCenter", "Center", "RightCenter",
            "BottomLeft", "BottomCenter", "BottomRight"
        };
        ss << "          \"anchor\": \"" << anchorNames[static_cast<int>(anchor)] << "\",\n";
        // Save normalized offset for consistency across different window sizes
        ss << "          \"anchorOffset\": " << WriteVec2(transform->GetNormalizedAnchorOffset()) << "\n";
        ss << "        }";
        return ss.str();
    }

    std::string SceneSerializer::WriteUIButtonComponent(std::shared_ptr<UIButtonComponent> button)
    {
        std::stringstream ss;
        ss << "        \"UIButtonComponent\": {\n";
        ss << "          \"text\": \"" << EscapeString(button->GetText()) << "\",\n";
        // Save font path if set
        std::string fontPath = button->GetFontPath();
        if (!fontPath.empty())
        {
            ss << "          \"fontPath\": \"" << EscapeString(fontPath) << "\",\n";
        }
        // Save actual font size being used (not stored value)
        ss << "          \"fontSize\": " << button->GetFontSize() << ",\n";
        ss << "          \"color\": " << WriteVec4(button->GetColor()) << ",\n";
        ss << "          \"hoverColor\": " << WriteVec4(button->GetHoverColor()) << ",\n";
        ss << "          \"pressedColor\": " << WriteVec4(button->GetPressedColor()) << ",\n";
        ss << "          \"textColor\": " << WriteVec4(button->GetTextColor());
        
        // Save script type if set
        std::string scriptType = button->GetScriptTypeName();
        if (!scriptType.empty())
        {
            ss << ",\n          \"scriptType\": \"" << EscapeString(scriptType) << "\"";
        }
        
        ss << "\n        }";
        return ss.str();
    }

    std::string SceneSerializer::WriteVec3(const glm::vec3& vec)
    {
        std::stringstream ss;
        ss << "[" << vec.x << ", " << vec.y << ", " << vec.z << "]";
        return ss.str();
    }

    std::string SceneSerializer::WriteVec2(const glm::vec2& vec)
    {
        std::stringstream ss;
        ss << "[" << vec.x << ", " << vec.y << "]";
        return ss.str();
    }

    std::string SceneSerializer::WriteVec4(const glm::vec4& vec)
    {
        std::stringstream ss;
        ss << "[" << vec.x << ", " << vec.y << ", " << vec.z << ", " << vec.w << "]";
        return ss.str();
    }

    std::string SceneSerializer::EscapeString(const std::string& str)
    {
        std::string result;
        for (char c : str)
        {
            if (c == '"') result += "\\\"";
            else if (c == '\\') result += "\\\\";
            else if (c == '\n') result += "\\n";
            else if (c == '\r') result += "\\r";
            else if (c == '\t') result += "\\t";
            else result += c;
        }
        return result;
    }

    bool SceneSerializer::ParseScene(const std::string& json, ScenePtr scene, CoreWeakPtr core)
    {
        // Simple JSON parsing - extract gameObjects array
        size_t gameObjectsStart = json.find("\"gameObjects\":");
        if (gameObjectsStart == std::string::npos)
        {
            std::cerr << "SceneSerializer: Could not find gameObjects array" << std::endl;
            return false;
        }

        // Find the array start
        size_t arrayStart = json.find('[', gameObjectsStart);
        if (arrayStart == std::string::npos) return false;

        std::unordered_map<std::string, std::string> parentMap;
        std::unordered_map<std::string, GameObjectPtr> gameObjectMap;

        // Parse each GameObject
        int depth = 0;
        size_t objStart = arrayStart + 1;
        for (size_t i = arrayStart + 1; i < json.length(); i++)
        {
            if (json[i] == '{')
            {
                if (depth == 0) objStart = i;
                depth++;
            }
            else if (json[i] == '}')
            {
                depth--;
                if (depth == 0)
                {
                    std::string objJson = json.substr(objStart, i - objStart + 1);
                    std::string parentName;
                    if (auto gameObject = ParseGameObject(objJson, scene, core, parentName))
                    {
                        std::string objName = gameObject->GetName();
                        gameObjectMap[objName] = gameObject;
                        if (!parentName.empty())
                        {
                            parentMap[objName] = parentName;
                        }
                    }
                    objStart = i + 1;
                }
            }
            else if (json[i] == ']' && depth == 0)
            {
                break;
            }
        }
        
        // Restore parent relationships
        for (const auto& [childName, parentName] : parentMap)
        {
            auto childIt = gameObjectMap.find(childName);
            auto parentIt = gameObjectMap.find(parentName);
            
            if (childIt != gameObjectMap.end() && parentIt != gameObjectMap.end())
            {
                childIt->second->SetParent(parentIt->second);
            }
        }

        // Parse UIObjects
        size_t uiObjectsStart = json.find("\"uiObjects\":");
        if (uiObjectsStart != std::string::npos)
        {
            size_t uiArrayStart = json.find('[', uiObjectsStart);
            if (uiArrayStart != std::string::npos)
            {
                int uiDepth = 0;
                size_t uiObjStart = uiArrayStart + 1;
                for (size_t i = uiArrayStart + 1; i < json.length(); i++)
                {
                    if (json[i] == '{')
                    {
                        if (uiDepth == 0) uiObjStart = i;
                        uiDepth++;
                    }
                    else if (json[i] == '}')
                    {
                        uiDepth--;
                        if (uiDepth == 0)
                        {
                            std::string objJson = json.substr(uiObjStart, i - uiObjStart + 1);
                            ParseUIObject(objJson, scene, core);
                            uiObjStart = i + 1;
                        }
                    }
                    else if (json[i] == ']' && uiDepth == 0)
                    {
                        break;
                    }
                }
            }
        }

        // Parse post-processing settings
        size_t postProcessingStart = json.find("\"postProcessing\":");
        if (postProcessingStart != std::string::npos)
        {
            auto corePtr = core.lock();
            if (corePtr)
            {
                auto postProcessingSystem = corePtr->GetPostProcessingSystem();
                if (postProcessingSystem)
                {
                    // Extract enabled state
                    bool enabled = ExtractBoolValue(json.substr(postProcessingStart), "enabled", false);
                    
                    // Extract shader name
                    std::string shaderName = ExtractStringValue(json.substr(postProcessingStart), "shader");
                    
                    // Extract parameters - only load the three valid parameters
                    size_t parametersStart = json.find("\"parameters\":", postProcessingStart);
                    if (parametersStart != std::string::npos)
                    {
                        std::string paramsSection = json.substr(parametersStart);
                        
                        // Only extract the three valid parameters: blurPasses, blurDistance, gamma
                        float blurPasses = ExtractFloatValue(paramsSection, "blurPasses", 10.0f);
                        float blurDistance = ExtractFloatValue(paramsSection, "blurDistance", 2.5f);
                        float gamma = ExtractFloatValue(paramsSection, "gamma", 1.0f);
                        
                        postProcessingSystem->SetParameter("blurPasses", blurPasses);
                        postProcessingSystem->SetParameter("blurDistance", blurDistance);
                        postProcessingSystem->SetParameter("gamma", gamma);
                    }
                    
                    // Set shader and enabled state (shader must be set first to auto-enable)
                    if (!shaderName.empty())
                    {
                        postProcessingSystem->SetPostProcessingShader(shaderName);
                    }
                    postProcessingSystem->SetEnabled(enabled);
                }
            }
        }

        // Parse shadow settings
        size_t shadowSettingsStart = json.find("\"shadowSettings\":");
        if (shadowSettingsStart != std::string::npos)
        {
            auto corePtr = core.lock();
            if (corePtr)
            {
                auto renderSystem = corePtr->GetRenderSystem();
                if (renderSystem)
                {
                    // Extract enabled state
                    bool enabled = ExtractBoolValue(json.substr(shadowSettingsStart), "enabled", false);
                    
                    // Extract resolution
                    int resolution = ExtractIntValue(json.substr(shadowSettingsStart), "resolution", 2048);
                    
                    // Clamp resolution to reasonable values
                    if (resolution < 256)
                    {
                        resolution = 256;
                    }
                    else if (resolution > 8192)
                    {
                        resolution = 8192;
                    }
                    
                    // Set shadow settings
                    renderSystem->SetShadowResolution(resolution);
                    renderSystem->SetShadowEnabled(enabled);
                }
            }
        }

        // Parse background color
        size_t backgroundColorStart = json.find("\"backgroundColor\":");
        if (backgroundColorStart != std::string::npos)
        {
            std::string backgroundColorStr = ExtractArrayValue(json.substr(backgroundColorStart), "backgroundColor");
            if (!backgroundColorStr.empty())
            {
                glm::vec4 backgroundColor = ParseVec4(backgroundColorStr);
                scene->SetBackgroundColor(backgroundColor);
            }
        }

        return true;
    }

    GameObjectPtr SceneSerializer::ParseGameObject(const std::string& jsonObj, ScenePtr scene, CoreWeakPtr core, std::string& outParentName)
    {
        std::string name = ExtractStringValue(jsonObj, "name");
        if (name.empty()) name = "GameObject";
        
        outParentName = ExtractStringValue(jsonObj, "parent");

        auto gameObject = scene->CreateGameObject();
        gameObject->SetName(name);

        // Find components object
        size_t componentsStart = jsonObj.find("\"components\":");
        if (componentsStart == std::string::npos)
        {
            std::cerr << "SceneSerializer: Could not find 'components' key in GameObject JSON" << std::endl;
            return nullptr;
        }

        size_t compObjStart = jsonObj.find('{', componentsStart);
        if (compObjStart == std::string::npos)
        {
            std::cerr << "SceneSerializer: Could not find components object start '{' in GameObject JSON" << std::endl;
            return nullptr;
        }

        // Parse each component
        std::vector<std::pair<std::string, std::string>> components;
        // We start inside the components object (after the opening {), so depth = 1
        int depth = 1;
        size_t compStart = 0;
        std::string currentKey;
        bool inKey = false;
        size_t keyStart = 0;

        for (size_t i = compObjStart + 1; i < jsonObj.length(); i++)
        {
            char c = jsonObj[i];
            
            if (c == '"' && depth == 1)
            {
                // Check if this is the start of a key (not inside a string value)
                if (!inKey)
                {
                    // Start of a key
                    keyStart = i + 1;
                    inKey = true;
                }
                else
                {
                    // End of a key
                    currentKey = jsonObj.substr(keyStart, i - keyStart);
                    inKey = false;
                }
            }
            else if (c == '{')
            {
                depth++;
                if (depth == 2)
                {
                    // Start of component value object
                    compStart = i;
                }
            }
            else if (c == '}')
            {
                depth--;
                if (depth == 1)
                {
                    // End of component value object
                    std::string compJson = jsonObj.substr(compStart, i - compStart + 1);
                    components.push_back({currentKey, compJson});
                    currentKey.clear();
                }
                else if (depth == 0)
                {
                    // End of components object
                    break;
                }
            }
        }

        // First, check if GameObject will have a RigidbodyComponent
        bool willHaveRigidbody = false;
        for (const auto& [compType, compJson] : components)
        {
            if (compType == "RigidbodyComponent")
            {
                willHaveRigidbody = true;
                break;
            }
        }
        
        // Create components
        for (const auto& [compType, compJson] : components)
        {
            // Pass willHaveRigidbody flag to ParseComponent for TransformComponent
            // Note: We always set position from file on load/reload (physics will take over in game mode)
            if (compType == "TransformComponent")
            {
                ParseTransformComponent(compJson, gameObject, willHaveRigidbody);
            }
            else
            {
                ParseComponent(compType, compJson, gameObject);
            }
        }

        return gameObject;
    }

    bool SceneSerializer::ParseUIObject(const std::string& jsonObj, ScenePtr scene, CoreWeakPtr core)
    {
        // Create UIObject first (constructor generates unique default name)
        auto uiObject = scene->CreateUIObject();
        
        // Extract name from JSON
        std::string name = ExtractStringValue(jsonObj, "name");
        
        // Only generate name from button text if name is truly empty (not if it's "UIObject" which might be a valid name)
        // This prevents "ButtonButton" issue when button text is "Button"
        if (name.empty())
        {
            // Try to extract button text to create a unique name
            size_t buttonStart = jsonObj.find("\"UIButtonComponent\":");
            if (buttonStart != std::string::npos)
            {
                std::string buttonText = ExtractStringValue(jsonObj.substr(buttonStart), "text");
                if (!buttonText.empty())
                {
                    name = buttonText + "Button";
                }
                // If no button text found, keep the auto-generated name from constructor
            }
            // If name is still empty, keep the auto-generated name
        }
        
        // Set the name (either from JSON or generated from button text, or keep auto-generated)
        if (!name.empty())
        {
            uiObject->SetName(name);
        }

        // Find components object
        size_t componentsStart = jsonObj.find("\"components\":");
        if (componentsStart == std::string::npos)
        {
            std::cerr << "SceneSerializer: Could not find 'components' key in UIObject JSON" << std::endl;
            return false;
        }

        size_t compObjStart = jsonObj.find('{', componentsStart);
        if (compObjStart == std::string::npos)
        {
            std::cerr << "SceneSerializer: Could not find components object start '{' in UIObject JSON" << std::endl;
            return false;
        }

        // Parse each component (similar to GameObject)
        // We start inside the components object (after the opening {), so depth = 1
        std::vector<std::pair<std::string, std::string>> components;
        int depth = 1;
        size_t compStart = 0;
        std::string currentKey;
        bool inKey = false;
        size_t keyStart = 0;

        for (size_t i = compObjStart + 1; i < jsonObj.length(); i++)
        {
            char c = jsonObj[i];
            
            if (c == '"' && depth == 1)
            {
                // Check if this is the start of a key (not inside a string value)
                if (!inKey)
                {
                    // Start of a key
                    keyStart = i + 1;
                    inKey = true;
                }
                else
                {
                    // End of a key
                    currentKey = jsonObj.substr(keyStart, i - keyStart);
                    inKey = false;
                }
            }
            else if (c == '{')
            {
                depth++;
                if (depth == 2)
                {
                    // Start of component value object
                    compStart = i;
                }
            }
            else if (c == '}')
            {
                depth--;
                if (depth == 1)
                {
                    // End of component value object
                    std::string compJson = jsonObj.substr(compStart, i - compStart + 1);
                    components.push_back({currentKey, compJson});
                    currentKey.clear();
                }
                else if (depth == 0)
                {
                    // End of components object
                    break;
                }
            }
        }

        // Create components
        for (const auto& [compType, compJson] : components)
        {
            ParseUIComponent(compType, compJson, uiObject);
        }

        return true;
    }

    void SceneSerializer::ParseTransformComponent(const std::string& componentJson, GameObjectPtr gameObject, bool willHaveRigidbody)
    {
        // TransformComponent is added by default in CreateGameObject, so get existing one
        auto transform = gameObject->GetComponent<TransformComponent>();
        if (!transform)
        {
            // Fallback: add if somehow missing (shouldn't happen)
            transform = gameObject->AddComponent<TransformComponent>();
        }
        
        // Extract array values directly from JSON
        std::string posStr = ExtractArrayValue(componentJson, "position");
        std::string rotStr = ExtractArrayValue(componentJson, "rotation");
        std::string scaleStr = ExtractArrayValue(componentJson, "scale");
        glm::vec3 pos = ParseVec3(posStr);
        glm::vec3 rot = ParseVec3(rotStr);
        glm::vec3 scale = ParseVec3(scaleStr);
        
        // CRITICAL: Always set position from file when loading/reloading scene
        // This ensures:
        // 1. Initial position is set correctly from scene file
        // 2. Editor reload restores saved positions
        // Physics system will take over position control when game mode starts
        // The physics system only updates position during game mode, not in editor
        transform->SetPosition(pos);
        
        // Always set rotation and scale (these aren't controlled by physics)
        transform->SetRotation(rot);
        transform->SetScale(scale);
    }

    void SceneSerializer::ParseComponent(const std::string& componentType, const std::string& componentJson, GameObjectPtr gameObject)
    {
        if (componentType == "TransformComponent")
        {
            // This should not be called directly - use ParseTransformComponent instead
            // But keep this for backwards compatibility
            ParseTransformComponent(componentJson, gameObject, false);
        }
        else if (componentType == "RenderComponent")
        {
            auto render = gameObject->AddComponent<RenderComponent>();
            std::string model = ExtractStringValue(componentJson, "model");
            std::string texture = ExtractStringValue(componentJson, "texture");
            std::string shader = ExtractStringValue(componentJson, "shader");
            if (!model.empty())
            {
                render->SetModel(model);
            }
            if (!texture.empty())
            {
                render->SetTexture(texture);
            }
            if (!shader.empty())
            {
                render->SetShaderName(shader);
                // Load shader from ResourceManager
                auto core = gameObject->GetCore();
                if (core)
                {
                    auto& resourceManager = ResourceManager::GetInstance();
                    auto shaderPtr = resourceManager.GetShader(shader);
                    if (shaderPtr)
                    {
                        render->SetShader(shaderPtr);
                    }
                }
            }
            
            // Load texture filter (optional, defaults to Linear; Nearest for pixelated objects)
            std::string textureFilterStr = ExtractStringValue(componentJson, "textureFilter");
            if (textureFilterStr == "Nearest")
                render->SetTextureFilter(TextureFilter::Nearest);
            else
                render->SetTextureFilter(TextureFilter::Linear);

            // Load texture tiling properties (optional, defaults to false and 1,1)
            bool tilingEnabled = ExtractBoolValue(componentJson, "textureTilingEnabled", false);
            std::string tilingScaleStr = ExtractArrayValue(componentJson, "textureTilingScale");
            glm::vec2 tilingScale = tilingScaleStr.empty() ? glm::vec2(1.0f, 1.0f) : ParseVec2(tilingScaleStr);
            render->SetTextureTilingEnabled(tilingEnabled);
            render->SetTextureTilingScale(tilingScale);
            
            // Load backface culling property (optional, defaults to false)
            bool disableBackfaceCulling = ExtractBoolValue(componentJson, "disableBackfaceCulling", false);
            render->SetDisableBackfaceCulling(disableBackfaceCulling);
        }
        else if (componentType == "CameraComponent")
        {
            auto camera = gameObject->AddComponent<CameraComponent>();
            float fov = ExtractFloatValue(componentJson, "fov", 45.0f);
            float nearPlane = ExtractFloatValue(componentJson, "near", 0.1f);
            float farPlane = ExtractFloatValue(componentJson, "far", 100.0f);
            camera->SetFOV(fov);
            camera->SetNearFar(nearPlane, farPlane);
            
            // Set aspect ratio and update vectors
            auto core = gameObject->GetCore();
            if (core)
            {
                auto windowSystem = core->GetWindowSystem();
                if (windowSystem)
                {
                    float aspect = windowSystem->GetAspectRatio();
                    camera->SetAspectRatio(aspect);
                }
            }
            camera->UpdateVectors();
        }
        else if (componentType == "ScriptComponent")
        {
            auto script = gameObject->AddComponent<ScriptComponent>();
            std::string scriptType = ExtractStringValue(componentJson, "scriptType");
            script->SetScriptTypeName(scriptType);
        }
        else if (componentType == "ShaderUniformComponent")
        {
            auto uniforms = gameObject->AddComponent<ShaderUniformComponent>();
            std::string shaderName = ExtractStringValue(componentJson, "shaderName");
            uniforms->SetShaderName(shaderName);
            
            // Set up dynamic uniform for Lava shader
            if (shaderName == "Lava")
            {
                auto core = gameObject->GetCore();
                if (core)
                {
                    uniforms->SetDynamicUniform<float>("uTime", [core]() { return core->GetScaledTime(5.0f); });
                }
            }
        }
        else if (componentType == "BoxColliderComponent")
        {
            auto boxCollider = gameObject->AddComponent<BoxColliderComponent>();
            std::string centerOffsetStr = ExtractArrayValue(componentJson, "centerOffset");
            std::string halfExtentsStr = ExtractArrayValue(componentJson, "halfExtents");
            
            glm::vec3 centerOffset = centerOffsetStr.empty() ? glm::vec3(0.0f) : ParseVec3(centerOffsetStr);
            glm::vec3 halfExtents = halfExtentsStr.empty() ? glm::vec3(0.5f) : ParseVec3(halfExtentsStr);
            bool isTrigger = ExtractBoolValue(componentJson, "isTrigger", false);
            
            boxCollider->SetCenterOffset(centerOffset);
            boxCollider->SetHalfExtents(halfExtents);
            boxCollider->SetIsTrigger(isTrigger);
        }
        else if (componentType == "RigidbodyComponent")
        {
            auto rigidbody = gameObject->AddComponent<RigidbodyComponent>();
            float mass = ExtractFloatValue(componentJson, "mass", 1.0f);
            bool useGravity = ExtractBoolValue(componentJson, "useGravity", true);
            
            // Extract initial velocity (optional, defaults to 0,0,0)
            std::string initialVelStr = ExtractArrayValue(componentJson, "initialVelocity");
            glm::vec3 initialVelocity(0.0f, 0.0f, 0.0f);
            if (!initialVelStr.empty())
            {
                initialVelocity = ParseVec3(initialVelStr);
            }
            
            // Extract restitution and friction (optional, use default values from constructor)
            float restitution = ExtractFloatValue(componentJson, "restitution", 0.3f);
            float friction = ExtractFloatValue(componentJson, "friction", 0.2f);
            
            rigidbody->SetMass(mass);
            rigidbody->SetUseGravity(useGravity);
            rigidbody->SetInitialVelocity(initialVelocity);
            rigidbody->SetRestitution(restitution);
            rigidbody->SetFriction(friction);
        }
        else if (componentType == "PointLightComponent")
        {
            auto pointLight = gameObject->AddComponent<PointLightComponent>();
            
            // Extract color (optional, defaults to white)
            std::string colorStr = ExtractArrayValue(componentJson, "color");
            glm::vec3 color = colorStr.empty() ? glm::vec3(1.0f, 1.0f, 1.0f) : ParseVec3(colorStr);
            
            // Extract amounts and intensity (optional, use default values)
            float diffuseAmount = ExtractFloatValue(componentJson, "diffuseAmount", 1.0f);
            float specularAmount = ExtractFloatValue(componentJson, "specularAmount", 1.0f);
            float intensity = ExtractFloatValue(componentJson, "intensity", 1.0f);
            float range = ExtractFloatValue(componentJson, "range", 10.0f);
            
            pointLight->SetColor(color);
            pointLight->SetDiffuseAmount(diffuseAmount);
            pointLight->SetSpecularAmount(specularAmount);
            pointLight->SetIntensity(intensity);
            pointLight->SetRange(range);
        }
        else if (componentType == "AudioSourceComponent")
        {
            auto audioSource = gameObject->AddComponent<AudioSourceComponent>();
            
            std::string audioPath = ExtractStringValue(componentJson, "audioPath");
            float volume = ExtractFloatValue(componentJson, "volume", 1.0f);
            bool loop = ExtractBoolValue(componentJson, "loop", false);
            bool playOnStart = ExtractBoolValue(componentJson, "playOnStart", false);
            bool useProximity = ExtractBoolValue(componentJson, "useProximity", true);
            float radius = ExtractFloatValue(componentJson, "radius", 10.0f);
            float falloffGradient = ExtractFloatValue(componentJson, "falloffGradient", 1.0f);
            
            audioSource->SetAudioPath(audioPath);
            audioSource->SetVolume(volume);
            audioSource->SetLoop(loop);
            audioSource->SetPlayOnStart(playOnStart);
            audioSource->SetUseProximity(useProximity);
            audioSource->SetRadius(radius);
            audioSource->SetFalloffGradient(falloffGradient);
        }
        else if (componentType == "AudioListenerComponent")
        {
            gameObject->AddComponent<AudioListenerComponent>();
        }
    }

    void SceneSerializer::ParseUIComponent(const std::string& componentType, const std::string& componentJson, UIObjectPtr uiObject)
    {
        if (componentType == "UITransformComponent")
        {
            // UITransformComponent is added by default in CreateUIObject, so get existing one
            auto transform = uiObject->GetComponent<UITransformComponent>();
            if (!transform)
            {
                // Fallback: add if somehow missing (shouldn't happen)
                transform = uiObject->AddComponent<UITransformComponent>();
            }
            
            // Parse size (always required)
            glm::vec2 size = ParseVec2(ExtractArrayValue(componentJson, "size"));
            transform->SetSize(size);
            
            // Parse anchor (required - editor always sets this)
            std::string anchorStr = ExtractStringValue(componentJson, "anchor");
            UITransformComponent::Anchor anchor = UITransformComponent::Anchor::BottomLeft;  // Default fallback
            
            if (anchorStr == "TopLeft") anchor = UITransformComponent::Anchor::TopLeft;
            else if (anchorStr == "TopCenter") anchor = UITransformComponent::Anchor::TopCenter;
            else if (anchorStr == "TopRight") anchor = UITransformComponent::Anchor::TopRight;
            else if (anchorStr == "LeftCenter") anchor = UITransformComponent::Anchor::LeftCenter;
            else if (anchorStr == "Center") anchor = UITransformComponent::Anchor::Center;
            else if (anchorStr == "RightCenter") anchor = UITransformComponent::Anchor::RightCenter;
            else if (anchorStr == "BottomLeft") anchor = UITransformComponent::Anchor::BottomLeft;
            else if (anchorStr == "BottomCenter") anchor = UITransformComponent::Anchor::BottomCenter;
            else if (anchorStr == "BottomRight") anchor = UITransformComponent::Anchor::BottomRight;
            
            // Parse anchor offset (required - editor always sets this)
            std::string offsetStr = ExtractArrayValue(componentJson, "anchorOffset");
            glm::vec2 anchorOffset = offsetStr.empty() ? glm::vec2(0.0f, 0.0f) : ParseVec2(offsetStr);
            
            // Get current window/viewport size for restoring anchor state
            auto core = uiObject->GetCore();
            if (core)
            {
                int currentWidth = 1280;  // Default fallback
                int currentHeight = 720;   // Default fallback
                
                // Get current window/viewport size
                auto windowSystem = core->GetWindowSystem();
                if (windowSystem)
                {
                    currentWidth = windowSystem->GetWidth();
                    currentHeight = windowSystem->GetHeight();
                }
                
                // In editor mode, prefer viewport size if available
                if (core->IsEditorMode())
                {
                    auto editorSystem = core->GetEditorSystem();
                    if (editorSystem)
                    {
                        int viewportWidth, viewportHeight;
                        editorSystem->GetSceneViewSize(viewportWidth, viewportHeight);
                        if (viewportWidth > 0 && viewportHeight > 0)
                        {
                            currentWidth = viewportWidth;
                            currentHeight = viewportHeight;
                        }
                    }
                }
                
                // Ensure we have valid dimensions
                if (currentWidth <= 0 || currentHeight <= 0)
                {
                    currentWidth = 1280;
                    currentHeight = 720;
                }
                
                // Restore anchor state with saved offset
                transform->RestoreAnchorState(anchor, anchorOffset, currentWidth, currentHeight);
            }
        }
        else if (componentType == "UIButtonComponent")
        {
            auto button = uiObject->AddComponent<UIButtonComponent>();
            std::string text = ExtractStringValue(componentJson, "text");
            int fontSize = ExtractIntValue(componentJson, "fontSize", 0);
            button->SetText(text);
            
            // Parse font path if present
            std::string fontPath = ExtractStringValue(componentJson, "fontPath");
            if (!fontPath.empty())
            {
                button->SetFontPath(fontPath);
            }
            
            // If fontSize is 0 or not specified, get default from UISystem
            if (fontSize <= 0)
            {
                auto core = uiObject->GetCore();
                if (core)
                {
                    auto uiSystem = core->GetUISystem();
                    if (uiSystem)
                    {
                        fontSize = static_cast<int>(uiSystem->GetFontSize());
                    }
                    else
                    {
                        fontSize = 32;  // Fallback default
                    }
                }
                else
                {
                    fontSize = 32;  // Fallback default
                }
            }
            button->SetFontSize(static_cast<unsigned int>(fontSize));
            
            // Parse colors (editor always saves these)
            std::string colorStr = ExtractArrayValue(componentJson, "color");
            glm::vec4 color = colorStr.empty() ? glm::vec4(0.3f, 0.3f, 0.7f, 1.0f) : ParseVec4(colorStr);
            button->SetColor(color);
            
            std::string hoverColorStr = ExtractArrayValue(componentJson, "hoverColor");
            glm::vec4 hoverColor = hoverColorStr.empty() ? glm::vec4(0.4f, 0.4f, 0.8f, 1.0f) : ParseVec4(hoverColorStr);
            button->SetHoverColor(hoverColor);
            
            std::string pressedColorStr = ExtractArrayValue(componentJson, "pressedColor");
            glm::vec4 pressedColor = pressedColorStr.empty() ? glm::vec4(0.2f, 0.2f, 0.6f, 1.0f) : ParseVec4(pressedColorStr);
            button->SetPressedColor(pressedColor);
            
            // Parse text color (editor always saves this)
            std::string textColorStr = ExtractArrayValue(componentJson, "textColor");
            glm::vec4 textColor = textColorStr.empty() ? glm::vec4(1.0f, 1.0f, 1.0f, 1.0f) : ParseVec4(textColorStr);
            button->SetTextColor(textColor);
            
            // Parse script type if present
            std::string scriptType = ExtractStringValue(componentJson, "scriptType");
            if (!scriptType.empty())
            {
                button->SetScriptTypeName(scriptType);
            }
        }
        else if (componentType == "UITextComponent")
        {
            auto text = uiObject->AddComponent<UITextComponent>();
            std::string textContent = ExtractStringValue(componentJson, "text");
            int fontSize = ExtractIntValue(componentJson, "fontSize", 0);
            text->SetText(textContent);
            
            // Parse font path if present
            std::string fontPath = ExtractStringValue(componentJson, "fontPath");
            if (!fontPath.empty())
            {
                text->SetFontPath(fontPath);
            }
            
            // If fontSize is 0 or not specified, get default from UISystem
            if (fontSize <= 0)
            {
                auto core = uiObject->GetCore();
                if (core)
                {
                    auto uiSystem = core->GetUISystem();
                    if (uiSystem)
                    {
                        fontSize = static_cast<int>(uiSystem->GetFontSize());
                    }
                    else
                    {
                        fontSize = 32;  // Fallback default
                    }
                }
                else
                {
                    fontSize = 32;  // Fallback default
                }
            }
            text->SetFontSize(static_cast<unsigned int>(fontSize));
            
            // Parse color (editor always saves this)
            std::string colorStr = ExtractArrayValue(componentJson, "color");
            glm::vec4 color = colorStr.empty() ? glm::vec4(1.0f, 1.0f, 1.0f, 1.0f) : ParseVec4(colorStr);
            text->SetColor(color);
        }
        else if (componentType == "ScriptComponent")
        {
            auto script = uiObject->AddComponent<ScriptComponent>();
            std::string scriptType = ExtractStringValue(componentJson, "scriptType");
            script->SetScriptTypeName(scriptType);
        }
    }

    std::string SceneSerializer::WriteUITextComponent(std::shared_ptr<UITextComponent> text)
    {
        std::stringstream ss;
        ss << "        \"UITextComponent\": {\n";
        ss << "          \"text\": \"" << EscapeString(text->GetText()) << "\",\n";
        // Save font path if set
        std::string fontPath = text->GetFontPath();
        if (!fontPath.empty())
        {
            ss << "          \"fontPath\": \"" << EscapeString(fontPath) << "\",\n";
        }
        // Save actual font size being used (not stored value)
        ss << "          \"fontSize\": " << text->GetFontSize() << ",\n";
        ss << "          \"color\": " << WriteVec4(text->GetColor()) << "\n";
        ss << "        }";
        return ss.str();
    }

    glm::vec3 SceneSerializer::ParseVec3(const std::string& json)
    {
        glm::vec3 result(0.0f);
        // Find array pattern [x, y, z] with optional whitespace
        // Allow spaces: [ -5, 0, 0 ] or [-5,0,0] or [ -5,0,0 ]
        std::regex vec3Regex(R"(\[\s*([-\d.]+)\s*,\s*([-\d.]+)\s*,\s*([-\d.]+)\s*\])");
        std::smatch match;
        if (std::regex_search(json, match, vec3Regex))
        {
            result.x = std::stof(match[1].str());
            result.y = std::stof(match[2].str());
            result.z = std::stof(match[3].str());
        }
        else
        {
            std::cerr << "SceneSerializer::ParseVec3: Failed to parse vec3 from: " << json << std::endl;
        }
        return result;
    }

    glm::vec2 SceneSerializer::ParseVec2(const std::string& json)
    {
        glm::vec2 result(0.0f);
        // Allow optional whitespace: [ x, y ] or [x,y] or [ x,y ]
        std::regex vec2Regex(R"(\[\s*([-\d.]+)\s*,\s*([-\d.]+)\s*\])");
        std::smatch match;
        if (std::regex_search(json, match, vec2Regex))
        {
            result.x = std::stof(match[1].str());
            result.y = std::stof(match[2].str());
        }
        else
        {
            std::cerr << "SceneSerializer::ParseVec2: Failed to parse vec2 from: " << json << std::endl;
        }
        return result;
    }

    glm::vec4 SceneSerializer::ParseVec4(const std::string& json)
    {
        glm::vec4 result(0.0f);
        // Allow optional whitespace: [ x, y, z, w ] or [x,y,z,w] or [ x,y,z,w ]
        std::regex vec4Regex(R"(\[\s*([-\d.]+)\s*,\s*([-\d.]+)\s*,\s*([-\d.]+)\s*,\s*([-\d.]+)\s*\])");
        std::smatch match;
        if (std::regex_search(json, match, vec4Regex))
        {
            result.x = std::stof(match[1].str());
            result.y = std::stof(match[2].str());
            result.z = std::stof(match[3].str());
            result.w = std::stof(match[4].str());
        }
        else
        {
            std::cerr << "SceneSerializer::ParseVec4: Failed to parse vec4 from: " << json << std::endl;
        }
        return result;
    }

    std::string SceneSerializer::ExtractArrayValue(const std::string& json, const std::string& key)
    {
        std::string searchKey = "\"" + key + "\":";
        size_t keyPos = json.find(searchKey);
        if (keyPos == std::string::npos) return "";

        size_t valueStart = json.find('[', keyPos + searchKey.length());
        if (valueStart == std::string::npos) return "";

        size_t valueEnd = json.find(']', valueStart);
        if (valueEnd == std::string::npos) return "";

        // Return the array including brackets: [x, y, z]
        return json.substr(valueStart, valueEnd - valueStart + 1);
    }

    std::string SceneSerializer::ExtractStringValue(const std::string& json, const std::string& key)
    {
        std::string searchKey = "\"" + key + "\":";
        size_t keyPos = json.find(searchKey);
        if (keyPos == std::string::npos) return "";

        size_t valueStart = json.find('"', keyPos + searchKey.length());
        if (valueStart == std::string::npos) return "";

        size_t valueEnd = json.find('"', valueStart + 1);
        if (valueEnd == std::string::npos) return "";

        std::string value = json.substr(valueStart + 1, valueEnd - valueStart - 1);
        // Unescape
        std::string result;
        for (size_t i = 0; i < value.length(); i++)
        {
            if (value[i] == '\\' && i + 1 < value.length())
            {
                if (value[i + 1] == '"')
                {
                    result += '"';
                    i++;
                }
                else if (value[i + 1] == '\\')
                {
                    result += '\\';
                    i++;
                }
                else if (value[i + 1] == 'n')
                {
                    result += '\n';
                    i++;
                }
                else if (value[i + 1] == 'r')
                {
                    result += '\r';
                    i++;
                }
                else if (value[i + 1] == 't')
                {
                    result += '\t';
                    i++;
                }
                else
                {
                    result += value[i];
                }
            }
            else
            {
                result += value[i];
            }
        }
        return result;
    }

    float SceneSerializer::ExtractFloatValue(const std::string& json, const std::string& key, float defaultValue)
    {
        std::string searchKey = "\"" + key + "\":";
        size_t keyPos = json.find(searchKey);
        if (keyPos == std::string::npos) return defaultValue;

        size_t valueStart = keyPos + searchKey.length();
        // Skip whitespace
        while (valueStart < json.length() && (json[valueStart] == ' ' || json[valueStart] == '\t'))
            valueStart++;

        size_t valueEnd = valueStart;
        while (valueEnd < json.length() && 
               json[valueEnd] != ',' && json[valueEnd] != '}' && json[valueEnd] != '\n')
            valueEnd++;

        try
        {
            return std::stof(json.substr(valueStart, valueEnd - valueStart));
        }
        catch (...)
        {
            return defaultValue;
        }
    }

    int SceneSerializer::ExtractIntValue(const std::string& json, const std::string& key, int defaultValue)
    {
        std::string searchKey = "\"" + key + "\":";
        size_t keyPos = json.find(searchKey);
        if (keyPos == std::string::npos) return defaultValue;

        size_t valueStart = keyPos + searchKey.length();
        while (valueStart < json.length() && (json[valueStart] == ' ' || json[valueStart] == '\t'))
            valueStart++;

        size_t valueEnd = valueStart;
        while (valueEnd < json.length() && 
               json[valueEnd] != ',' && json[valueEnd] != '}' && json[valueEnd] != '\n')
            valueEnd++;

        try
        {
            return std::stoi(json.substr(valueStart, valueEnd - valueStart));
        }
        catch (...)
        {
            return defaultValue;
        }
    }

    bool SceneSerializer::ExtractBoolValue(const std::string& json, const std::string& key, bool defaultValue)
    {
        std::string searchKey = "\"" + key + "\":";
        size_t keyPos = json.find(searchKey);
        if (keyPos == std::string::npos) return defaultValue;

        size_t valueStart = keyPos + searchKey.length();
        while (valueStart < json.length() && (json[valueStart] == ' ' || json[valueStart] == '\t'))
            valueStart++;

        size_t valueEnd = valueStart;
        while (valueEnd < json.length() && 
               json[valueEnd] != ',' && json[valueEnd] != '}' && json[valueEnd] != '\n')
            valueEnd++;

        std::string valueStr = json.substr(valueStart, valueEnd - valueStart);
        if (valueStr == "true") return true;
        if (valueStr == "false") return false;
        return defaultValue;
    }
}
