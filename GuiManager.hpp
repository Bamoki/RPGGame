#pragma once
#include <SDL3/SDL.h>
#include <SDL3/SDL_render.h>
#include "imgui.h"
#include "Camera.hpp"

class Player;

// GuiManager.hpp
class GuiManager {
public:
    GuiManager();
    ~GuiManager();

    void Init(SDL_Window* window, SDL_Renderer* renderer);
    void Shutdown();
    void ProcessEvent(SDL_Event* event); 
    void Render();

    void SetPlayer(Player* player);
	void SetCamera(Camera* camera);

    void SetShowHitBoxFlag(bool* flag);

    void UpdateFPS(float deltaTime) {
		elapsedTime += deltaTime;
        frameCount += 1.0f;

        if (elapsedTime >= 1.0f) {
            fps = frameCount / elapsedTime;
            elapsedTime = 0.0f;
            frameCount = 0;
		}
    }

private:
    SDL_Renderer* renderer;
    Player* player = nullptr;
    bool* showHitbox = nullptr;
	Camera* camera = nullptr;
    float fps = 0.0f;
	float frameCount = 0;
    float elapsedTime = 0.0f;
};
