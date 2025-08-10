#pragma once
#include <iostream>
#include <SDL3/SDL.h>
#include <vector>
#include "Camera.hpp"

class Debug {
public: 
    static void DrawHitbox(SDL_Renderer* renderer, const SDL_FRect& rect, SDL_Color color, const Camera& camera) {
        SDL_FRect screenRect = camera.Apply(rect);
        SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
        SDL_RenderRect(renderer, &screenRect);
    }

    static void DrawRects(SDL_Renderer* renderer, const std::vector<SDL_FRect>& rects, SDL_Color color, const Camera& camera) {
        for (const auto& rect : rects) {
            DrawHitbox(renderer, rect, color, camera);
        }
    }
};