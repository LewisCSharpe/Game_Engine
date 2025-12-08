#include "Game.h"
#include <iostream>
#include <stdexcept>

#undef main

int main()
{
    std::cout << "Starting ECS Game Engine..." << std::endl;

    try
    {
        ENGINE::Game game;
        game.Initialize();
        game.Run();
        game.Shutdown();

        std::cout << "Game exited successfully!" << std::endl;
        return 0;
    }
    catch (const std::exception& e)
    {
        std::cerr << "Fatal error: " << e.what() << std::endl;
        return -1;
    }
}