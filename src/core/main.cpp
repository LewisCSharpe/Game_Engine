#include "SceneManager.h"
#include <iostream>

#undef main

int main()
{
    std::cout << "=======================================" << std::endl;
    std::cout << "    Game Engine - Editor Mode" << std::endl;
    std::cout << "=======================================" << std::endl;
    std::cout << "Starting in Editor Mode..." << std::endl;
    std::cout << "  - ImGui Editor Interface" << std::endl;
    std::cout << "  - Scene Hierarchy" << std::endl;
    std::cout << "  - Scene View with Editor Camera" << std::endl;
    std::cout << "  - Inspector Panel" << std::endl;
    std::cout << "=======================================" << std::endl;

    try
    {
        ENGINE::SceneManager sceneManager("Game Engine Editor", 1280, 720, "assets");
        // SceneManager will load SimpleTestScene by default
        sceneManager.Run();
    }
    catch (const std::exception& e)
    {
        std::cerr << "Fatal error: " << e.what() << std::endl;
        return 1;
    }

    std::cout << "=======================================" << std::endl;
    std::cout << "    Editor Exited Successfully" << std::endl;
    std::cout << "=======================================" << std::endl;

    return 0;
}