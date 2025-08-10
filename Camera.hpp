#pragma once 
#include <SDL3/SDL.h>

class Camera {
public: 
	Camera(int screenWidth, int screeneight);

	void SetPosition(float x, float y);
	void Move(float dx, float dy);

	// Setters
	void SetZoom(float zoom);


	SDL_FRect Apply(const SDL_FRect& worldRect) const;
	SDL_FPoint Apply(const SDL_FPoint& worldPoint) const;

	float GetZoom() const;
	int GetScreenWidth() const { return screenWidth; }
	int GetScreenHeight() const { return screenHeight; }
	SDL_FRect GetWorldBounds() const {
		float worldWidth = screenWidth / zoom;
		float worldHeight = screenHeight / zoom;

		return {
			x - worldWidth / 2.0f,    
			y - worldHeight / 2.0f,   
			worldWidth,
			worldHeight
		};
	}

private:
	float x, y;
	float zoom = 1.0;
	int screenWidth, screenHeight;
};