#include "Player.hpp"
#include <iostream>
#include "idk.hpp"

Player::Player(int x, int y, int w, int h, SDL_Color color)
    : color(color), speed(200.0f) {
    rect = { static_cast<float>(x), static_cast<float>(y),
             static_cast<float>(w), static_cast<float>(h) };
}

Player::~Player() {}

void Player::HandleInput(const SDL_Event& event) {
    if (event.type == SDL_EVENT_KEY_DOWN || event.type == SDL_EVENT_KEY_UP) {
        bool pressed = (event.type == SDL_EVENT_KEY_DOWN);

        switch (event.key.scancode) {
        case SDL_SCANCODE_W: keyW = pressed; break;
        case SDL_SCANCODE_S: keyS = pressed; break;
        case SDL_SCANCODE_A: keyA = pressed; break;
        case SDL_SCANCODE_D: keyD = pressed; break;
        case SDL_SCANCODE_UP:    keyW = pressed; break;
        case SDL_SCANCODE_DOWN:  keyS = pressed; break;
        case SDL_SCANCODE_LEFT:  keyA = pressed; break;
        case SDL_SCANCODE_RIGHT: keyD = pressed; break;
        case SDL_SCANCODE_LSHIFT:
            speed += pressed ? speedRun : -speedRun;
            break;
        default: break;
        }
        moveX = keyD - keyA;  // Si D presionado: 1, A: -1
        moveY = keyS - keyW;
    }
}



void Player::Update(float deltaTime, TileMap& tilemap) {
    SDL_FRect nextRect = rect;
    speedX = speed;
    speedY = speed;
    
    
    nextRect.x += moveX * speedX * deltaTime;
    if (!tilemap.checkColision(nextRect)) {
        rect.x = nextRect.x;
    } else {
        speedX = 0;
	}

    nextRect = rect;
	nextRect.y += moveY * speedY * deltaTime;
    if(!tilemap.checkColision(nextRect)) {
        rect.y = nextRect.y;
    }
    else {
        speedY = 0;
    }

    hitbox.x = rect.x;
    hitbox.y = rect.y;
    hitbox.w = rect.w;
    hitbox.h = rect.h;

    if (speed < 0) speed = 0;

    if (moveX != 0 || moveY != 0) {
		const float diagFactor = 0.7071f; // 1/sqrt(2)
		speedX *= diagFactor;
		speedY *= diagFactor;
    }

    if (tilemap.checkTeleport(hitbox)) {
        std::cout << "¡Teletransporte activado! Player::Update" << std::endl;
	}
}

void Player::Render(SDL_Renderer* renderer, const Camera& camera) {
    SDL_FRect drawRect = camera.Apply(rect);

    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
    SDL_RenderFillRect(renderer, &drawRect);

}

SDL_Rect Player::GetRect() const {
    return SDL_Rect{
        static_cast<int>(rect.x),
        static_cast<int>(rect.y),
        static_cast<int>(rect.w),
        static_cast<int>(rect.h)
    };
}

SDL_FRect Player::GetHitbox() const {
    return hitbox;
}

void Player::SetPos(float x, float y) {
    rect.x = x;
    rect.y = y;

    hitbox.x = rect.x;
    hitbox.y = rect.y;
    hitbox.w = rect.w;
    hitbox.h = rect.h;
}
