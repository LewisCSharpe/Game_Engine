#pragma once

#include "Scene.h"
#include <string>

namespace ENGINE
{
    /**
     * @brief Scene class that loads from .scene files instead of hardcoded Setup()
     */
    class LoadedScene : public Scene
    {
    public:
        LoadedScene(CoreWeakPtr core, const std::string& sceneFilePath);
        virtual ~LoadedScene() = default;

        virtual void Setup() override;
        virtual void Update(float deltaTime) override;
        virtual void UpdateUI(float deltaTime) override;

        // Scene file management
        const std::string& GetSceneFilePath() const { return m_sceneFilePath; }
        void SetSceneFilePath(const std::string& filepath) { m_sceneFilePath = filepath; }

    private:
        std::string m_sceneFilePath;
    };
}
