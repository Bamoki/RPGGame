#pragma once
#include <SDL3/SDL.h>
#include <string>
#include "GuiManager.hpp"
#include "idk.hpp"
#include "Camera.hpp"

class GameCore {
public:
	GameCore(const std::string& title, int width, int height);
	~GameCore();

	bool Init();
	void Run();
	void Shutdown();
	void render(float dt);

private:
	SDL_Window* window = nullptr;
	SDL_Renderer* renderer = nullptr;
	bool isRunning = false;

	GuiManager gui;

	std::string windowTitle;
	int windowWidth;
	int windowHeight;
	bool showHitBox = false;
	TileMap tileMap;
	Camera camera{ 0,0 };
	std::string pendingMapChange = "";
	float pendingSpawnX = 5, pendingSpawnY = 5;
	bool mapChangeRequested = false;
};