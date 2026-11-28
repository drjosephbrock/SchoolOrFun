#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include "game/Game.h"

int main(int argc, char** argv) {
    Game game;
    game.parseArgs(argc, argv);
    if (!game.init()) return 1;
    game.run();
    game.shutdown();
    return 0;
}
