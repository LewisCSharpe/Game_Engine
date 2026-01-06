#pragma once

#include <GL/glew.h>

namespace ENGINE
{
    /**
     * @brief Basic UI rendering system (placeholder for future expansion)
     */
    class UISystem
    {
    public:
        UISystem();
        ~UISystem();

        /**
         * @brief Initialize UI system
         */
        void Initialize();

        /**
         * @brief Begin UI rendering (sets up state)
         */
        void BeginRender();

        /**
         * @brief Render UI elements (placeholder)
         */
        void Render();

        /**
         * @brief End UI rendering (restores state)
         */
        void EndRender();

        /**
         * @brief Cleanup resources
         */
        void Cleanup();

    private:
        bool m_initialized;
    };
}
