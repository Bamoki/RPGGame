#include "GuiManager.hpp"
#include <imgui_impl_sdl3.h>
#include <imgui_impl_sdlrenderer3.h>
#include "Player.hpp"
#include "Camera.hpp"

GuiManager::GuiManager() {}

GuiManager::~GuiManager() {}

void GuiManager::Init(SDL_Window* window, SDL_Renderer* renderer) {
	this->renderer = renderer;

	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGui::StyleColorsDark();

	ImGui_ImplSDL3_InitForSDLRenderer(window,renderer);
	ImGui_ImplSDLRenderer3_Init(renderer);
}

void GuiManager::Shutdown() {
    ImGui_ImplSDLRenderer3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
}

void GuiManager::ProcessEvent(SDL_Event* event) {
    if (event)
        ImGui_ImplSDL3_ProcessEvent(event);
}

void GuiManager::Render() {
    ImGui_ImplSDL3_NewFrame();
    ImGui_ImplSDLRenderer3_NewFrame();
    ImGui::NewFrame();

	ImGui::SetNextWindowPos(ImVec2(10, 10), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(200, 100), ImGuiCond_Always);

    ImGui::Begin("HUD", nullptr,
        ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoBackground // puedes quitar esto si quieres color
    );
    if (player) {

        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.2f, 0.2f, 1.0f)); // Rojo
        ImGui::Text("HP: %d", player->GetHP());
        ImGui::PopStyleColor();


        ImGui::Text("XP: %d", player->GetXP());
    }
    ImGui::End();

    // Ventana de depuracion
    ImGui::Begin("Debug");

    // FPS info
    ImGui::Text("FPS GAME: %.1f", fps);

    
	// Hitbox info
    if (showHitbox) {
        ImGui::Checkbox("Mostrar hitbox", showHitbox);
    }

	// Camera info 
    if (camera) {
		float zoom = camera->GetZoom();
        if( ImGui::SliderFloat("Zoom de la camara", &zoom, 0.1f, 10.0f)) {
            camera->SetZoom(roundf(zoom * 2.0f) / 2.0f);
		}
        if (ImGui::Button("Resetear camara")) {
            camera->SetPosition(0, 0);
            camera->SetZoom(2.0f);
            std::cout << "Reset camera" << std::endl;
		}
    }
    else 
        {
        ImGui::Text("No hay camara asignada.");
	}

    // Player info
    if (player) {
        ImGui::Text("Pos. del jugador:");
        ImGui::Text("X: %.2f", player->GetX());
        ImGui::Text("Y: %.2f", player->GetY());

        float speed = player->GetSpeed();
        if (ImGui::SliderFloat("Velocidad", &speed, 0.0f, 200.0f)) {
            player->SetSpeed(speed);
        }

        float speedRun = player->GetSpeedRun();
        if (ImGui::SliderFloat("Velocidad al Correr", &speedRun, 0.0f, 200.0f)) {
            player->SetSpeedRun(speedRun);
        }

    }
    else {
		ImGui::Text("No hay jugador asignado.");
    }
        

    ImGui::End();

    ImGui::Render();
    ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), renderer);
}


void GuiManager::SetPlayer(Player* player) {
    this->player = player;
}

void GuiManager::SetShowHitBoxFlag(bool* flag) {
    showHitbox = flag;
}

void GuiManager::SetCamera(Camera* camera) {
    this->camera = camera;
}