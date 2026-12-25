#include <SFML/Graphics.hpp>
#include "Game.h"

int main()
{
    std::srand(static_cast<unsigned int>(time(NULL)));

    Game game;

    // Game loop
    while (game.IsRunning())
    {
        game.PollEvents();
        game.Update();
        game.Render();
    }
}