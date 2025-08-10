#include "Camera.hpp"

Camera::Camera(int screenWidth, int screenHeight)
    : x(0), y(0), zoom(2.0), screenWidth(screenWidth), screenHeight(screenHeight) {
}

void Camera::SetPosition(float newX, float newY) {
    x = newX;
    y = newY;
}

void Camera::Move(float dx, float dy) {
    x += dx;
    y += dy;
}

void Camera::SetZoom(float newZoom) {
    if (newZoom > 0.1) {
        zoom = newZoom;
    }
}

float Camera::GetZoom() const {
    return zoom;
}

SDL_FRect Camera::Apply(const SDL_FRect& worldRect) const {
    SDL_FRect screenRect;
    screenRect.x = (worldRect.x - x) * zoom + screenWidth / 2.0f;
    screenRect.y = (worldRect.y - y) * zoom + screenHeight / 2.0f;
    screenRect.w = worldRect.w * zoom;
    screenRect.h = worldRect.h * zoom;
    return screenRect;
}

SDL_FPoint Camera::Apply(const SDL_FPoint& worldPoint) const {
    SDL_FPoint screenPoint;
    screenPoint.x = (worldPoint.x - x) * zoom + screenWidth / 2.0f;
    screenPoint.y = (worldPoint.y - y) * zoom + screenHeight / 2.0f;
    return screenPoint;
}
