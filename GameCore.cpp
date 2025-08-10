#include "GameCore.hpp"
#include "Player.hpp"
#include <iostream>
#include <SDL3/SDL.h>
#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_sdlrenderer3.h>
#include <SDL3_image/SDL_image.h>
#include "debug.hpp"
#include "camera.hpp"

Player player(32, 32, 32, 32, { 255, 0, 0, 255 }); // Rojo

GameCore::GameCore(const std::string& title, int width, int height)
    : windowTitle(title), windowWidth(width), windowHeight(height), camera(width,height) {}

GameCore::~GameCore() {
    Shutdown();
}

bool GameCore::Init() {
    //INIT SDL
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("Couldn't initialize SDL: %s", SDL_GetError());
        return false;
    }
    std::cout << "SDL se inicializo correctamente\n";

    window = SDL_CreateWindow(windowTitle.c_str(), windowWidth, windowHeight, SDL_WINDOW_RESIZABLE);
    if (!window) {
        std::cerr << "No se pudo crear la ventana: " << SDL_GetError() << std::endl;
        return false;
    }

    renderer = SDL_CreateRenderer(window, nullptr);
    if (!renderer) {
        std::cerr << "No se pudo crear el renderer: " << SDL_GetError() << std::endl;
        return false;
    }
    // INIT TILEMAP
    if (!tileMap.loadFromFile("assets/testLevel.json", renderer)) {
        std::cerr << "Error cargando tilemap" << std::endl;
        return 1;
    }

	//tileMap.debugTilemap();

    

    tileMap.onMapChange = [&](const std::string& newMap, float spawnX, float spawnY) {
        pendingMapChange = newMap;
        pendingSpawnX = spawnX;
        pendingSpawnY = spawnY;
        mapChangeRequested = true;
    };



    //INIT IMGUI
    gui.Init(window, renderer);
	gui.SetPlayer(&player);
	gui.SetCamera(&camera);
	gui.SetShowHitBoxFlag(&showHitBox);

    isRunning = true;

    // INIT CAMERA
	SDL_FRect playerRect = player.GetHitbox();
    camera.SetPosition(playerRect.x + playerRect.w / 2, playerRect.y + playerRect.h / 2);

    return true;
}

void GameCore::Run() {
    SDL_Event event;
    Uint64 lastTime = SDL_GetTicks();
    while (isRunning) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT)
                isRunning = false;

            if (event.type == SDL_EVENT_KEY_DOWN) {
                if (event.key.scancode == SDL_SCANCODE_K) {
                    showHitBox = !showHitBox;
                }
            }

            gui.ProcessEvent(&event);
            player.HandleInput(event);
        }
        

        Uint64 currentTime = SDL_GetTicks();
        float deltaTime = (currentTime - lastTime) / 1000.0f;
        lastTime = currentTime;

		SDL_FRect playerRect = player.GetHitbox();
		camera.SetPosition(playerRect.x + playerRect.w / 2, playerRect.y + playerRect.h / 2);

        player.Update(deltaTime,tileMap);


        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);

        tileMap.render(renderer, camera);
        player.Render(renderer, camera);
        if (showHitBox) {
            Debug::DrawRects(renderer, tileMap.getCollisionRects(camera), { 255, 0, 0, 100 }, camera);
            Debug::DrawRects(renderer, tileMap.getTeleportRects(camera), { 0, 150, 255, 100 }, camera);
			Debug::DrawHitbox(renderer, {player.GetHitbox()}, { 0, 255, 0, 255 }, camera);
        }

     

        gui.UpdateFPS(deltaTime);
        gui.Render();

        if (mapChangeRequested) {
            tileMap.loadFromFile(pendingMapChange, renderer);
            tileMap.teleportActivated = false;
            player.SetPos(pendingSpawnX, pendingSpawnY);
            mapChangeRequested = false;
        }

        SDL_RenderPresent(renderer);
    }
}

void GameCore::render(float dt) {
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);

    // TEMPORAL: Usar renderDebug en lugar de render normal
    //tileMap.renderDebug(renderer, camera);  Cambia esto temporalmente
	tileMap.render(renderer, camera);

    player.Render(renderer, camera);

    if (showHitBox) {
        Debug::DrawRects(renderer, tileMap.getCollisionRects(camera), { 255, 0, 0, 100 }, camera); // Pasé la cámara
        Debug::DrawHitbox(renderer, { player.GetHitbox() }, { 0, 255, 0, 255 }, camera);
    }

    gui.UpdateFPS(dt);
    gui.Render();
    SDL_RenderPresent(renderer);
}

void GameCore::Shutdown() {
    if (renderer) {
        SDL_DestroyRenderer(renderer);
        renderer = nullptr;
    }
    if (window) {
        SDL_DestroyWindow(window);
        window = nullptr;
    }
    SDL_Quit();
	gui.Shutdown();
}