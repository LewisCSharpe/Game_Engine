#include "SceneSerializer.h"
#include "EditorScene.h"
#include "GameObject.h"
#include "UIObject.h"
#include "TransformComponent.h"
#include "RenderComponent.h"
#include "CameraComponent.h"
#include "ScriptComponent.h"
#include "ShaderUniformComponent.h"
#include "UITransformComponent.h"
#include "UIButtonComponent.h"
#include "ResourceManager.h"
#include "WindowSystem.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <algorithm>
#include <regex>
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

        std::ofstream file(filepath);
        if (!file.is_open())
        {
            std::cerr << "SceneSerializer: Failed to open file for writing: " << filepath << std::endl;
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

        file << "\n  ]\n";
        file << "}\n";

        file.close();
        std::cout << "SceneSerializer: Successfully saved scene to " << filepath << std::endl;
        return true;
    }

    ScenePtr SceneSerializer::DeserializeScene(const std::string& filepath, CoreWeakPtr core)
    {
        // Create EditorScene with the filepath
        auto scene = std::make_shared<EditorScene>(core, filepath);
        
        // Populate it from file
        if (!PopulateSceneFromFile(scene, filepath))
        {
            return nullptr;
        }

        std::cout << "SceneSerializer: Successfully loaded scene from " << filepath << std::endl;
        return scene;
    }

    bool SceneSerializer::PopulateSceneFromFile(ScenePtr scene, const std::string& filepath)
    {
        if (!scene)
        {
            std::cerr << "SceneSerializer: Scene is null" << std::endl;
            return false;
        }

        std::ifstream file(filepath);
        if (!file.is_open())
        {
            std::cerr << "SceneSerializer: Failed to open file for reading: " << filepath << std::endl;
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

        std::cout << "SceneSerializer: Parsing scene file (" << json.length() << " bytes)" << std::endl;
        if (!ParseScene(json, scene, scene->GetWeakCore()))
        {
            std::cerr << "SceneSerializer: Failed to parse scene file" << std::endl;
            return false;
        }

        std::cout << "SceneSerializer: Successfully populated scene from file" << std::endl;
        return true;
    }

    std::string SceneSerializer::WriteGameObject(GameObjectPtr gameObject)
    {
        std::stringstream ss;
        ss << "    {\n";
        ss << "      \"name\": \"" << EscapeString(gameObject->GetName()) << "\",\n";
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

        ss << "\n      }\n";
        ss << "    }";
        return ss.str();
    }

    std::string SceneSerializer::WriteUIObject(UIObjectPtr uiObject)
    {
        std::stringstream ss;
        ss << "    {\n";
        ss << "      \"name\": \"UIObject\",\n";  // UIObjects don't have names yet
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
        ss << "          \"shader\": \"" << EscapeString(render->GetShaderName()) << "\"\n";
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
        ss << "        \"UITransformComponent\": {\n";
        ss << "          \"position\": " << WriteVec2(transform->GetPosition()) << ",\n";
        ss << "          \"size\": " << WriteVec2(transform->GetSize()) << "\n";
        ss << "        }";
        return ss.str();
    }

    std::string SceneSerializer::WriteUIButtonComponent(std::shared_ptr<UIButtonComponent> button)
    {
        std::stringstream ss;
        ss << "        \"UIButtonComponent\": {\n";
        ss << "          \"text\": \"" << EscapeString(button->GetText()) << "\",\n";
        ss << "          \"fontSize\": " << button->GetFontSize() << "\n";
        ss << "        }";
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
        std::cout << "SceneSerializer::ParseScene: Starting to parse scene JSON..." << std::endl;
        
        // Simple JSON parsing - extract gameObjects array
        size_t gameObjectsStart = json.find("\"gameObjects\":");
        if (gameObjectsStart == std::string::npos)
        {
            std::cerr << "SceneSerializer: Could not find gameObjects array" << std::endl;
            return false;
        }
        
        std::cout << "SceneSerializer::ParseScene: Found gameObjects array at position " << gameObjectsStart << std::endl;

        // Find the array start
        size_t arrayStart = json.find('[', gameObjectsStart);
        if (arrayStart == std::string::npos) return false;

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
                    if (!ParseGameObject(objJson, scene, core))
                    {
                        std::cerr << "SceneSerializer: Failed to parse GameObject" << std::endl;
                    }
                    objStart = i + 1;
                }
            }
            else if (json[i] == ']' && depth == 0)
            {
                break;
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

        return true;
    }

    bool SceneSerializer::ParseGameObject(const std::string& jsonObj, ScenePtr scene, CoreWeakPtr core)
    {
        // Extract name
        std::string name = ExtractStringValue(jsonObj, "name");
        if (name.empty()) name = "GameObject";

        // Create GameObject
        auto gameObject = scene->CreateGameObject();
        gameObject->SetName(name);
        std::cout << "SceneSerializer: Created GameObject '" << name << "' (ptr: " << gameObject.get() << ")" << std::endl;

        // Find components object
        size_t componentsStart = jsonObj.find("\"components\":");
        if (componentsStart == std::string::npos)
        {
            std::cerr << "SceneSerializer: Could not find 'components' key in GameObject JSON" << std::endl;
            return false;
        }

        size_t compObjStart = jsonObj.find('{', componentsStart);
        if (compObjStart == std::string::npos)
        {
            std::cerr << "SceneSerializer: Could not find components object start '{' in GameObject JSON" << std::endl;
            return false;
        }

        // Parse each component
        std::vector<std::pair<std::string, std::string>> components;
        // We start inside the components object (after the opening {), so depth = 1
        int depth = 1;
        size_t compStart = 0;
        std::string currentKey;
        bool inKey = false;
        size_t keyStart = 0;
        
        std::cout << "SceneSerializer: Starting component extraction for GameObject '" << name << "'" << std::endl;
        std::cout << "SceneSerializer: compObjStart = " << compObjStart << ", JSON length = " << jsonObj.length() << std::endl;
        //std::cout << "SceneSerializer: Components JSON substring: " << jsonObj.substr(compObjStart, std::min(200UL, jsonObj.length() - compObjStart)) << std::endl;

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
                    std::cout << "SceneSerializer: Found component key: '" << currentKey << "'" << std::endl;
                }
            }
            else if (c == '{')
            {
                depth++;
                if (depth == 2)
                {
                    // Start of component value object
                    compStart = i;
                    std::cout << "SceneSerializer: Component '" << currentKey << "' starts at position " << i << std::endl;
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
                    std::cout << "SceneSerializer: Extracted component '" << currentKey << "' (JSON length: " << compJson.length() << ")" << std::endl;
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
        std::cout << "SceneSerializer: Found " << components.size() << " components for GameObject '" << name << "'" << std::endl;
        for (const auto& [compType, compJson] : components)
        {
            std::cout << "SceneSerializer: Parsing component '" << compType << "' for GameObject '" << name << "'" << std::endl;
            ParseComponent(compType, compJson, gameObject);
            std::cout << "SceneSerializer: Added " << compType << " to GameObject '" << name << "'" << std::endl;
        }

        return true;
    }

    bool SceneSerializer::ParseUIObject(const std::string& jsonObj, ScenePtr scene, CoreWeakPtr core)
    {
        // Create UIObject
        auto uiObject = scene->CreateUIObject();

        // Find components object
        size_t componentsStart = jsonObj.find("\"components\":");
        if (componentsStart == std::string::npos) return false;

        size_t compObjStart = jsonObj.find('{', componentsStart);
        if (compObjStart == std::string::npos) return false;

        // Parse each component (similar to GameObject)
        std::vector<std::pair<std::string, std::string>> components;
        int depth = 0;
        size_t compStart = compObjStart + 1;
        std::string currentKey;

        for (size_t i = compObjStart + 1; i < jsonObj.length(); i++)
        {
            if (jsonObj[i] == '"' && depth == 1)
            {
                size_t keyEnd = jsonObj.find('"', i + 1);
                if (keyEnd != std::string::npos)
                {
                    currentKey = jsonObj.substr(i + 1, keyEnd - i - 1);
                    i = keyEnd;
                }
            }
            else if (jsonObj[i] == '{')
            {
                if (depth == 1) compStart = i;
                depth++;
            }
            else if (jsonObj[i] == '}')
            {
                depth--;
                if (depth == 1)
                {
                    std::string compJson = jsonObj.substr(compStart, i - compStart + 1);
                    components.push_back({currentKey, compJson});
                }
                else if (depth == 0)
                {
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

    void SceneSerializer::ParseComponent(const std::string& componentType, const std::string& componentJson, GameObjectPtr gameObject)
    {
        std::cout << "SceneSerializer::ParseComponent: Parsing '" << componentType << "' (JSON length: " << componentJson.length() << ")" << std::endl;
        
        if (componentType == "TransformComponent")
        {
            auto transform = gameObject->AddComponent<TransformComponent>();
            // Extract array values directly from JSON
            glm::vec3 pos = ParseVec3(ExtractArrayValue(componentJson, "position"));
            glm::vec3 rot = ParseVec3(ExtractArrayValue(componentJson, "rotation"));
            glm::vec3 scale = ParseVec3(ExtractArrayValue(componentJson, "scale"));
            transform->SetPosition(pos);
            transform->SetRotation(rot);
            transform->SetScale(scale);
        }
        else if (componentType == "RenderComponent")
        {
            auto render = gameObject->AddComponent<RenderComponent>();
            std::string model = ExtractStringValue(componentJson, "model");
            std::string texture = ExtractStringValue(componentJson, "texture");
            std::string shader = ExtractStringValue(componentJson, "shader");
            std::cout << "SceneSerializer: RenderComponent - model: '" << model << "', texture: '" << texture << "', shader: '" << shader << "'" << std::endl;
            if (!model.empty())
            {
                render->SetModel(model);
                std::cout << "SceneSerializer: RenderComponent - SetModel called for '" << model << "'" << std::endl;
            }
            if (!texture.empty())
            {
                render->SetTexture(texture);
                std::cout << "SceneSerializer: RenderComponent - SetTexture called for '" << texture << "'" << std::endl;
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
            
            // Set up dynamic uniform for Lava shader (like in SimpleTestScene)
            if (shaderName == "Lava")
            {
                auto core = gameObject->GetCore();
                if (core)
                {
                    uniforms->SetDynamicUniform<float>("uTime", [core]() { return core->GetScaledTime(5.0f); });
                }
            }
        }
    }

    void SceneSerializer::ParseUIComponent(const std::string& componentType, const std::string& componentJson, UIObjectPtr uiObject)
    {
        if (componentType == "UITransformComponent")
        {
            auto transform = uiObject->AddComponent<UITransformComponent>();
            glm::vec2 pos = ParseVec2(ExtractArrayValue(componentJson, "position"));
            glm::vec2 size = ParseVec2(ExtractArrayValue(componentJson, "size"));
            transform->SetPosition(pos);
            transform->SetSize(size);
        }
        else if (componentType == "UIButtonComponent")
        {
            auto button = uiObject->AddComponent<UIButtonComponent>();
            std::string text = ExtractStringValue(componentJson, "text");
            int fontSize = ExtractIntValue(componentJson, "fontSize", 0);
            button->SetText(text);
            if (fontSize > 0) button->SetFontSize(fontSize);
            
            // Set up button callbacks (like in SimpleTestScene)
            auto core = uiObject->GetCore();
            if (core)
            {
                if (text == "Pause" || text == "Paused")
                {
                    button->SetOnClick([core]() {
                        if (core)
                        {
                            std::cout << "Pause button pressed" << std::endl;
                            core->SetPaused(!core->IsPaused());
                        }
                    });
                    // Set button colors
                    button->SetColor(glm::vec4(0.3f, 0.5f, 0.3f, 1.0f));
                    button->SetHoverColor(glm::vec4(0.4f, 0.6f, 0.4f, 1.0f));
                    button->SetPressedColor(glm::vec4(0.2f, 0.4f, 0.2f, 1.0f));
                }
                else if (text == "Exit")
                {
                    button->SetOnClick([core]() {
                        if (core)
                        {
                            std::cout << "Exit button pressed - returning to editor" << std::endl;
                            core->RequestReturnToEditor();
                        }
                    });
                    // Set button colors
                    button->SetColor(glm::vec4(0.7f, 0.3f, 0.3f, 1.0f));
                    button->SetHoverColor(glm::vec4(0.8f, 0.4f, 0.4f, 1.0f));
                    button->SetPressedColor(glm::vec4(0.6f, 0.2f, 0.2f, 1.0f));
                }
            }
        }
    }

    glm::vec3 SceneSerializer::ParseVec3(const std::string& json)
    {
        glm::vec3 result(0.0f);
        // Find array pattern [x, y, z]
        std::regex vec3Regex(R"(\[([-\d.]+),\s*([-\d.]+),\s*([-\d.]+)\])");
        std::smatch match;
        if (std::regex_search(json, match, vec3Regex))
        {
            result.x = std::stof(match[1].str());
            result.y = std::stof(match[2].str());
            result.z = std::stof(match[3].str());
        }
        return result;
    }

    glm::vec2 SceneSerializer::ParseVec2(const std::string& json)
    {
        glm::vec2 result(0.0f);
        std::regex vec2Regex(R"(\[([-\d.]+),\s*([-\d.]+)\])");
        std::smatch match;
        if (std::regex_search(json, match, vec2Regex))
        {
            result.x = std::stof(match[1].str());
            result.y = std::stof(match[2].str());
        }
        return result;
    }

    glm::vec4 SceneSerializer::ParseVec4(const std::string& json)
    {
        glm::vec4 result(0.0f);
        std::regex vec4Regex(R"(\[([-\d.]+),\s*([-\d.]+),\s*([-\d.]+),\s*([-\d.]+)\])");
        std::smatch match;
        if (std::regex_search(json, match, vec4Regex))
        {
            result.x = std::stof(match[1].str());
            result.y = std::stof(match[2].str());
            result.z = std::stof(match[3].str());
            result.w = std::stof(match[4].str());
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
                if (value[i + 1] == '"') { result += '"'; i++; }
                else if (value[i + 1] == '\\') { result += '\\'; i++; }
                else if (value[i + 1] == 'n') { result += '\n'; i++; }
                else if (value[i + 1] == 'r') { result += '\r'; i++; }
                else if (value[i + 1] == 't') { result += '\t'; i++; }
                else result += value[i];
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
}
