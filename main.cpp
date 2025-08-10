#include <SDL3/SDL.h>
#include "GameCore.hpp"
#include <iostream>

int main() {
	GameCore game("RPG TEST", 900, 700);
	if (!game.Init()) return -1;

	game.Run();
	return 0;
}
