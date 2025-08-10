#pragma once 
#include <SDL3/SDL.h>
#include <string>
#include "idk.hpp"
#include "Camera.hpp"

class Player {
public:
	Player(int x, int y, int w, int h, SDL_Color color = { 255,255,255,255 });
	~Player();

	void HandleInput(const SDL_Event& ev);
	void Update(float deltaTime, TileMap& tilemap);
	void Render(SDL_Renderer* renderer, const Camera& camera);

	float GetX() const { return rect.x; }
	float GetY() const { return rect.y; }

	// Setters
	void SetSpeed(float s) { speed = s; }
	void SetSpeedRun(float s) { speedRun = s; }
	void SetHP(int hp) { HP = hp; }
	void SetPos(float x, float y);

	// Getters
	float GetSpeed() const { return speed; }
	float GetSpeedRun() const { return speedRun; }
	int GetHP() const { return HP; };
	int GetXP() const { return XP; };

	SDL_Rect GetRect() const;
	SDL_FRect GetHitbox() const;




private:
	SDL_FRect rect;
	SDL_FRect hitbox;
	
	SDL_Color color;
	float speed = 200.0f;
	float speedRun = 200.0f;

	int speedX = 0;
	int speedY = 0;

	float moveX = 0;
	float moveY = 0;
	float Hwidth = 32.0f, Hheight = 32.0f;

	int HP = 100;
	int XP = 0;

	bool keyW = false, keyA = false, keyS = false, keyD = false;

};