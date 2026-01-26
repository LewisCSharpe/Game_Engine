#pragma once

#include "Scene.h"
#include <string>

namespace ENGINE
{
    /**
     * @brief Scene class that loads from .scene files
     */
    class LoadedScene : public Scene
    {
    public:
        /**
         * @brief Construct loaded scene from file path
         */
        LoadedScene(CoreWeakPtr core, const std::string& sceneFilePath);
        virtual ~LoadedScene() = default;

        /**
         * @brief Setup scene from file
         */
        virtual void Setup() override;
        /**
         * @brief Update scene
         */
        virtual void Update(float deltaTime) override;
        /**
         * @brief Update UI objects
         */
        virtual void UpdateUI(float deltaTime) override;

        /**
         * @brief Get scene file path
         */
        const std::string& GetSceneFilePath() const { return m_sceneFilePath; }
        /**
         * @brief Set scene file path
         */
        void SetSceneFilePath(const std::string& filepath) { m_sceneFilePath = filepath; }

    private:
        std::string m_sceneFilePath;
    };
}
