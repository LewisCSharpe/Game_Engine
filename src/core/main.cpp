#include "SceneManager.h"
#include <iostream>

#undef main

int main()
{
    std::cout << "=======================================" << std::endl;
    std::cout << "    ECS Game Engine - Complete Demo" << std::endl;
    std::cout << "=======================================" << std::endl;
    std::cout << "Features:" << std::endl;
    std::cout << "  - Entity Component System" << std::endl;
    std::cout << "  - Physics Simulation" << std::endl;
    std::cout << "  - Input Management" << std::endl;
    std::cout << "  - Advanced Rendering" << std::endl;
    std::cout << "  - Player Controller" << std::endl;
    std::cout << "  - Camera System" << std::endl;
    std::cout << "  - Scene Management" << std::endl;
    std::cout << "=======================================" << std::endl;

    try
    {
        ENGINE::SceneManager sceneManager("Simple ECS Test", 800, 600, "assets");
        sceneManager.Run();
    }
    catch (const std::exception& e)
    {
        std::cerr << "Fatal error: " << e.what() << std::endl;
        return 1;
    }

    std::cout << "=======================================" << std::endl;
    std::cout << "    Game Exited Successfully" << std::endl;
    std::cout << "=======================================" << std::endl;

    return 0;
}