#pragma once
#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <nlohmann/json.hpp>
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <memory>
#include <unordered_map>
#include "Camera.hpp"

using json = nlohmann::json;

struct CollisionRect {
    float x, y, w, h;
};

struct TeleportTile {
    int tileId;
    std::string targetMap;
    float x, y; // Posición de spawn opcional en el nuevo mapa
};

struct Tileset {
    int firstgid = 0;
    std::string source;
    int tilewidth = 0;
    int tileheight = 0;
    int tilecount = 0;
    int columns = 0;
    std::string image;
    SDL_Texture* texture = nullptr;

    std::unordered_map<int, CollisionRect> collisions;
    std::unordered_map<int, TeleportTile> teleports; // Nuevos tiles de teleporte

    ~Tileset() {
        if (texture) {
            SDL_DestroyTexture(texture);
        }
    }
};

struct Layer {
    int id;
    std::string name;
    std::string type;
    int width;
    int height;
    std::vector<int> data;
    bool visible = true;
    float opacity = 1.0f;

    // NUEVO: Propiedades del layer
    std::string teleportMap = "";
    float spawnX = 0;
    float spawnY = 0;
};

class TileMap {
public:
    int width;
    int height;
    int tilewidth;
    int tileheight;
    std::vector<std::unique_ptr<Tileset>> tilesets;
    std::vector<std::unique_ptr<Layer>> layers;

    // Callback para cambio de mapa
    std::function<void(const std::string&, float, float)> onMapChange;

    // Para evitar teleportes repetidos
    bool teleportActivated = false;

    void unload() {
        for (auto& tileset : tilesets) {
            if (tileset->texture) {
                SDL_DestroyTexture(tileset->texture);
                tileset->texture = nullptr;
            }
        }
        tilesets.clear();
        layers.clear();
    }

    // Cargar tilemap desde archivo JSON
    bool loadFromFile(const std::string& filename, SDL_Renderer* renderer) {
        unload();
        try {
            std::ifstream file(filename);
            if (!file.is_open()) {
                std::cerr << "Error: No se pudo abrir " << filename << std::endl;
                return false;
            }

            json j;
            file >> j;

            // Propiedades básicas del mapa
            width = j["width"];
            height = j["height"];
            tilewidth = j["tilewidth"];
            tileheight = j["tileheight"];

            // Obtener directorio base
            std::string basePath = filename.substr(0, filename.find_last_of("/\\"));
            if (basePath == filename) basePath = ".";

            // Cargar tilesets
            if (!loadTilesets(j["tilesets"], renderer, basePath)) {
                return false;
            }

            // Cargar layers
            if (!loadLayers(j["layers"])) {
                return false;
            }

            std::cout << "Tilemap cargado exitosamente: " << width << "x" << height
                << " tiles (" << tilesets.size() << " tilesets, "
                << layers.size() << " layers)" << std::endl;

            return true;

        }
        catch (const std::exception& e) {
            std::cerr << "Error parseando JSON: " << e.what() << std::endl;
            return false;
        }
    }

    // Renderizar el tilemap
    void render(SDL_Renderer* renderer, const Camera& camera) {
        for (const auto& layer : layers) {
            if (!layer->visible || layer->type != "tilelayer") continue;

            renderLayer(*layer, renderer, camera);
        }
    }

    // Obtener tile ID en una posición específica
    int getTileAt(int x, int y, const std::string& layerName = "") {
        if (x < 0 || x >= width || y < 0 || y >= height) return 0;

        const Layer* targetLayer = nullptr;
        if (layerName.empty()) {
            targetLayer = layers.empty() ? nullptr : layers[0].get();
        }
        else {
            for (const auto& layer : layers) {
                if (layer->name == layerName) {
                    targetLayer = layer.get();
                    break;
                }
            }
        }

        if (!targetLayer || targetLayer->type != "tilelayer") return 0;

        int index = y * targetLayer->width + x;
        return (index < static_cast<int>(targetLayer->data.size())) ? targetLayer->data[index] : 0;
    }

    // Establecer tile en una posición específica
    void setTileAt(int x, int y, int tileId, const std::string& layerName = "") {
        if (x < 0 || x >= width || y < 0 || y >= height) return;

        Layer* targetLayer = nullptr;
        if (layerName.empty()) {
            targetLayer = layers.empty() ? nullptr : layers[0].get();
        }
        else {
            for (const auto& layer : layers) {
                if (layer->name == layerName) {
                    targetLayer = layer.get();
                    break;
                }
            }
        }

        if (!targetLayer || targetLayer->type != "tilelayer") return;

        int index = y * targetLayer->width + x;
        if (index < static_cast<int>(targetLayer->data.size())) {
            targetLayer->data[index] = tileId;
        }
    }

    bool checkColision(SDL_FRect playerBox) {
        // Calcular rango de tiles que podrían colisionar con el jugador
        int startX = std::max(0, static_cast<int>(playerBox.x / tilewidth) - 1);
        int endX = std::min(width, static_cast<int>((playerBox.x + playerBox.w) / tilewidth) + 2);
        int startY = std::max(0, static_cast<int>(playerBox.y / tileheight) - 1);
        int endY = std::min(height, static_cast<int>((playerBox.y + playerBox.h) / tileheight) + 2);

        for (const auto& layer : layers) {
            if (!layer->visible || layer->type != "tilelayer") continue;

            for (int y = startY; y < endY; y++) {
                for (int x = startX; x < endX; x++) {
                    int tileId = layer->data[y * layer->width + x];
                    if (tileId == 0) continue;

                    Tileset* tileset = nullptr;
                    for (int i = static_cast<int>(tilesets.size()) - 1; i >= 0; i--) {
                        if (tileId >= tilesets[i]->firstgid) {
                            tileset = tilesets[i].get();
                            break;
                        }
                    }
                    if (!tileset) continue;

                    int localId = tileId - tileset->firstgid;

                    auto it = tileset->collisions.find(localId);
                    if (it == tileset->collisions.end()) continue;

                    // Calcular posición del tile en mundo
                    float worldX = x * tilewidth + it->second.x;
                    float worldY = y * tileheight + it->second.y;
                    float w = it->second.w;
                    float h = it->second.h;

                    SDL_FRect tileBox = { worldX, worldY, w, h };

                    if (SDL_HasRectIntersectionFloat(&playerBox, &tileBox)) {
                        return true;
                    }
                }
            }
        }
        return false;
    }

    // MODIFICADA: Verificar teleporte considerando layers
    bool checkTeleport(SDL_FRect playerBox) {
        // Calcular posición central del jugador en tiles
        int centerX = static_cast<int>((playerBox.x + playerBox.w / 2) / tilewidth);
        int centerY = static_cast<int>((playerBox.y + playerBox.h / 2) / tileheight);

        if (centerX < 0 || centerX >= width || centerY < 0 || centerY >= height) {
            // Si el jugador está fuera del mapa, resetear flag
            teleportActivated = false;
            return false;
        }

        bool foundTeleport = false;

        // Verificar en todas las capas
        for (const auto& layer : layers) {
            if (!layer->visible || layer->type != "tilelayer") continue;

            int tileId = layer->data[centerY * layer->width + centerX];
            if (tileId == 0) continue; // No hay tile en esta posición

            // NUEVO: Si el layer tiene propiedad de teleporte
            if (!layer->teleportMap.empty()) {
                foundTeleport = true;

                // Solo activar si no se ha activado ya
                if (!teleportActivated) {
                    teleportActivated = true;

                    std::cout << "¡Teleporte detectado en layer '" << layer->name
                        << "'! Cambiando a mapa: " << layer->teleportMap << std::endl;

                    // Llamar callback si está configurado
                    std::string nextMap = layer->teleportMap;
                    float nextX = layer->spawnX;
                    float nextY = layer->spawnY;
                    if (onMapChange) {
                        onMapChange(layer->teleportMap, layer->spawnX, layer->spawnY);
                    }

                    return true;
                }
                break;
            }

            // EXISTENTE: Verificar teleportes por tile individual
            Tileset* tileset = nullptr;
            for (int i = static_cast<int>(tilesets.size()) - 1; i >= 0; i--) {
                if (tileId >= tilesets[i]->firstgid) {
                    tileset = tilesets[i].get();
                    break;
                }
            }
            if (!tileset) continue;

            int localId = tileId - tileset->firstgid;

            auto teleportIt = tileset->teleports.find(localId);
            if (teleportIt != tileset->teleports.end()) {
                foundTeleport = true;

                if (!teleportActivated) {
                    teleportActivated = true;
                    const TeleportTile& teleport = teleportIt->second;

                    std::cout << "¡Teleporte detectado en tile! Cambiando a mapa: " << teleport.targetMap << std::endl;

                    if (onMapChange) {
                        onMapChange(teleport.targetMap, teleport.x, teleport.y);
                    }

                    return true;
                }
                break;
            }
        }

        // Si no hay teleporte en la posición actual, resetear flag
        if (!foundTeleport) {
            teleportActivated = false;
        }

        return false;
    }

    // NUEVA FUNCIÓN: Obtener información de teleporte
    TeleportTile* getTeleportAt(int x, int y, const std::string& layerName = "") {
        if (x < 0 || x >= width || y < 0 || y >= height) return nullptr;

        const Layer* targetLayer = nullptr;
        if (layerName.empty()) {
            // Buscar en todas las capas
            for (const auto& layer : layers) {
                if (layer->type != "tilelayer") continue;

                int tileId = layer->data[y * layer->width + x];
                if (tileId == 0) continue;

                // Encontrar tileset
                for (int i = static_cast<int>(tilesets.size()) - 1; i >= 0; i--) {
                    if (tileId >= tilesets[i]->firstgid) {
                        int localId = tileId - tilesets[i]->firstgid;
                        auto it = tilesets[i]->teleports.find(localId);
                        if (it != tilesets[i]->teleports.end()) {
                            return &it->second;
                        }
                        break;
                    }
                }
            }
        }
        else {
            // Buscar en capa específica
            for (const auto& layer : layers) {
                if (layer->name == layerName && layer->type == "tilelayer") {
                    int tileId = layer->data[y * layer->width + x];
                    if (tileId == 0) return nullptr;

                    for (int i = static_cast<int>(tilesets.size()) - 1; i >= 0; i--) {
                        if (tileId >= tilesets[i]->firstgid) {
                            int localId = tileId - tilesets[i]->firstgid;
                            auto it = tilesets[i]->teleports.find(localId);
                            if (it != tilesets[i]->teleports.end()) {
                                return &it->second;
                            }
                            break;
                        }
                    }
                    break;
                }
            }
        }

        return nullptr;
    }

    std::vector<SDL_FRect> getCollisionRects(const Camera& camera) const {
        std::vector<SDL_FRect> collisionRects;

        // Solo obtener rects de colisión visibles
        SDL_FRect cameraBounds = camera.GetWorldBounds();
        int startX = std::max(0, static_cast<int>(cameraBounds.x / tilewidth) - 1);
        int endX = std::min(width, static_cast<int>((cameraBounds.x + cameraBounds.w) / tilewidth) + 2);
        int startY = std::max(0, static_cast<int>(cameraBounds.y / tileheight) - 1);
        int endY = std::min(height, static_cast<int>((cameraBounds.y + cameraBounds.h) / tileheight) + 2);

        for (const auto& layer : layers) {
            if (!layer->visible || layer->type != "tilelayer") continue;

            for (int y = startY; y < endY; y++) {
                for (int x = startX; x < endX; x++) {
                    int tileId = layer->data[y * layer->width + x];
                    if (tileId == 0) continue;

                    const Tileset* tileset = nullptr;
                    for (int i = static_cast<int>(tilesets.size()) - 1; i >= 0; i--) {
                        if (tileId >= tilesets[i]->firstgid) {
                            tileset = tilesets[i].get();
                            break;
                        }
                    }
                    if (!tileset) continue;

                    int localId = tileId - tileset->firstgid;

                    auto it = tileset->collisions.find(localId);
                    if (it == tileset->collisions.end()) continue;

                    const CollisionRect& coll = it->second;
                    SDL_FRect rect = {
                        x * tilewidth + coll.x,
                        y * tileheight + coll.y,
                        coll.w,
                        coll.h
                    };
                    collisionRects.push_back(rect);
                }
            }
        }

        return collisionRects;
    }

    void debugTilemap() const {
        std::cout << "=== DEBUG TILEMAP ===" << std::endl;
        std::cout << "Dimensiones: " << width << "x" << height << std::endl;
        std::cout << "Tile size: " << tilewidth << "x" << tileheight << std::endl;
        std::cout << "Tilesets: " << tilesets.size() << std::endl;
        std::cout << "Layers: " << layers.size() << std::endl;

        for (size_t i = 0; i < layers.size(); i++) {
            const auto& layer = layers[i];
            std::cout << "Layer " << i << ": " << layer->name
                << " (" << layer->type << ") "
                << layer->width << "x" << layer->height
                << " visible=" << layer->visible;

            // NUEVO: Mostrar info de teleporte de layer
            if (!layer->teleportMap.empty()) {
                std::cout << " [TELEPORTE -> " << layer->teleportMap
                    << " (" << layer->spawnX << ", " << layer->spawnY << ")]";
            }
            std::cout << std::endl;
        }

        for (size_t i = 0; i < tilesets.size(); i++) {
            const auto& tileset = tilesets[i];
            std::cout << "Tileset " << i << ": firstgid=" << tileset->firstgid
                << " texture=" << (tileset->texture ? "OK" : "NULL")
                << " collisions=" << tileset->collisions.size()
                << " teleports=" << tileset->teleports.size() << std::endl;

            // Debug de teleportes específicos
            for (const auto& teleportPair : tileset->teleports) {
                const TeleportTile& tp = teleportPair.second;
                std::cout << "  Teleporte ID " << teleportPair.first
                    << " -> " << tp.targetMap << " (" << tp.x << ", " << tp.y << ")" << std::endl;
            }
        }
        std::cout << "===================" << std::endl;
    }

    // Renderizar con orden específico para debugging
    void renderDebug(SDL_Renderer* renderer, const Camera& camera) {
        std::cout << "Renderizando " << layers.size() << " layers..." << std::endl;

        for (size_t i = 0; i < layers.size(); i++) {
            const auto& layer = layers[i];

            std::cout << "Renderizando layer " << i << ": " << layer->name << std::endl;

            if (!layer->visible || layer->type != "tilelayer") {
                std::cout << "  Saltando layer (invisible o no es tilelayer)" << std::endl;
                continue;
            }

            renderLayer(*layer, renderer, camera);
        }
    }

    std::vector<SDL_FRect> getTeleportRects(const Camera& camera) const {
        std::vector<SDL_FRect> teleportRects;

        // Solo obtener rects de teleporte visibles
        SDL_FRect cameraBounds = camera.GetWorldBounds();
        int startX = std::max(0, static_cast<int>(cameraBounds.x / tilewidth) - 1);
        int endX = std::min(width, static_cast<int>((cameraBounds.x + cameraBounds.w) / tilewidth) + 2);
        int startY = std::max(0, static_cast<int>(cameraBounds.y / tileheight) - 1);
        int endY = std::min(height, static_cast<int>((cameraBounds.y + cameraBounds.h) / tileheight) + 2);

        // 1. Verificar teleportes por layer (layers con propiedades de teleporte)
        for (const auto& layer : layers) {
            if (!layer->visible || layer->type != "tilelayer" || layer->teleportMap.empty()) continue;

            for (int y = startY; y < endY; y++) {
                for (int x = startX; x < endX; x++) {
                    int tileId = layer->data[y * layer->width + x];
                    if (tileId == 0) continue; // Tile vacío

                    // Si este layer tiene teleporte y hay un tile aquí, es un teleporte
                    SDL_FRect rect = {
                        static_cast<float>(x * tilewidth),
                        static_cast<float>(y * tileheight),
                        static_cast<float>(tilewidth),
                        static_cast<float>(tileheight)
                    };
                    teleportRects.push_back(rect);
                }
            }
        }

        // 2. Verificar teleportes por tile individual (tileset con teleportes específicos)
        for (const auto& layer : layers) {
            if (!layer->visible || layer->type != "tilelayer") continue;

            for (int y = startY; y < endY; y++) {
                for (int x = startX; x < endX; x++) {
                    int tileId = layer->data[y * layer->width + x];
                    if (tileId == 0) continue;

                    const Tileset* tileset = nullptr;
                    for (int i = static_cast<int>(tilesets.size()) - 1; i >= 0; i--) {
                        if (tileId >= tilesets[i]->firstgid) {
                            tileset = tilesets[i].get();
                            break;
                        }
                    }
                    if (!tileset) continue;

                    int localId = tileId - tileset->firstgid;

                    // Verificar si este tile tiene teleporte
                    auto it = tileset->teleports.find(localId);
                    if (it != tileset->teleports.end()) {
                        SDL_FRect rect = {
                            static_cast<float>(x * tilewidth),
                            static_cast<float>(y * tileheight),
                            static_cast<float>(tilewidth),
                            static_cast<float>(tileheight)
                        };
                        teleportRects.push_back(rect);
                    }
                }
            }
        }

        return teleportRects;
    }

    // Nueva función para renderizar teleportes como debug
    void renderTeleportDebug(SDL_Renderer* renderer, const Camera& camera) const {
        auto teleportRects = getTeleportRects(camera);

        // Configurar color para teleportes (azul con transparencia)
        SDL_SetRenderDrawColor(renderer, 0, 150, 255, 128); // Azul semi-transparente

        for (const auto& rect : teleportRects) {
            // Convertir a coordenadas de pantalla
            SDL_FRect screenRect = camera.Apply(rect);

            // Renderizar rectángulo relleno
            SDL_RenderFillRect(renderer, &screenRect);
        }

        // Configurar color para el borde (azul más oscuro)
        SDL_SetRenderDrawColor(renderer, 0, 100, 200, 255);

        for (const auto& rect : teleportRects) {
            // Convertir a coordenadas de pantalla
            SDL_FRect screenRect = camera.Apply(rect);

            // Renderizar borde
            SDL_RenderRect(renderer, &screenRect);
        }
    }

private:
    bool loadTilesets(const json& tilesetsJson, SDL_Renderer* renderer, const std::string& basePath) {
        for (const auto& tilesetJson : tilesetsJson) {
            auto tileset = std::make_unique<Tileset>();

            tileset->firstgid = tilesetJson["firstgid"];

            // Tileset embebido en el JSON
            if (tilesetJson.contains("image")) {
                tileset->image = tilesetJson["image"];
                tileset->tilewidth = tilesetJson["tilewidth"];
                tileset->tileheight = tilesetJson["tileheight"];
                tileset->tilecount = tilesetJson["tilecount"];
                tileset->columns = tilesetJson["columns"];

                // Construir ruta completa
                std::string fullPath = basePath + "/" + tileset->image;

                // Cargar textura
                SDL_Surface* surface = IMG_Load(fullPath.c_str());
                if (!surface) {
                    std::cerr << "Error cargando imagen: " << fullPath
                        << " - " << SDL_GetError() << std::endl;
                    return false;
                }

                // MODIFICADO: Procesar tiles con propiedades
                if (tilesetJson.contains("tiles")) {
                    for (const auto& tileEntry : tilesetJson["tiles"]) {
                        int id = tileEntry["id"];

                        // Procesar colisiones (código existente)
                        if (tileEntry.contains("objectgroup")) {
                            const auto& objects = tileEntry["objectgroup"]["objects"];
                            if (!objects.empty()) {
                                const auto& obj = objects[0];
                                CollisionRect rect;
                                rect.x = obj["x"];
                                rect.y = obj["y"];
                                rect.w = obj["width"];
                                rect.h = obj["height"];
                                tileset->collisions[id] = rect;
                            }
                        }

                        // NUEVO: Procesar propiedades de teleporte
                        if (tileEntry.contains("properties")) {
                            for (const auto& prop : tileEntry["properties"]) {
                                if (prop["name"] == "to_map" && prop["type"] == "string") {
                                    TeleportTile teleport;
                                    teleport.tileId = id;
                                    teleport.targetMap = prop["value"];
                                    teleport.x = 5; // Posición por defecto
                                    teleport.y = 5;
                                    bool debugSpawn = true;

                                    // Buscar propiedades adicionales de spawn
                                    for (const auto& spawnProp : tileEntry["properties"]) {
                                        if (spawnProp["name"] == "spawnX" &&
                                            (spawnProp["type"] == "float" || spawnProp["type"] == "int"))
                                        {
                                            teleport.x = spawnProp["value"];
                                        }

                                        if (spawnProp["name"] == "spawnY" &&
                                            (spawnProp["type"] == "float" || spawnProp["type"] == "int"))
                                        {
                                            teleport.y = spawnProp["value"];
                                            std::cout << "Spawn position for teleport: ("
                                                << teleport.x << ", " << teleport.y << ")" << std::endl;
                                        }

                                        std::cout << "Prop name: " << spawnProp["name"]
                                            << ", type: " << spawnProp["type"]
                                            << ", value: " << spawnProp["value"] << std::endl;
										
                                    }

                                    tileset->teleports[id] = teleport;

                                    std::cout << "Teleporte detectado - Tile ID: " << id
                                        << ", Target: " << teleport.targetMap
                                        << ", Spawn: (" << teleport.x << ", " << teleport.y << ")" << std::endl;



                                    

                                    break;
                                }
                            }
                        }
                    }
                }

                tileset->texture = SDL_CreateTextureFromSurface(renderer, surface);
                SDL_DestroySurface(surface);

                SDL_SetTextureScaleMode(tileset->texture, SDL_SCALEMODE_NEAREST);

                if (!tileset->texture) {
                    std::cerr << "Error creando textura: " << SDL_GetError() << std::endl;
                    return false;
                }
            }
            // Tileset externo (.tsx)
            else if (tilesetJson.contains("source")) {
                tileset->source = tilesetJson["source"];
                std::cout << "Tileset externo detectado: " << tileset->source << std::endl;
            }

            tilesets.push_back(std::move(tileset));
        }

        return true;
    }

    bool loadLayers(const json& layersJson) {
        for (const auto& layerJson : layersJson) {
            auto layer = std::make_unique<Layer>();

            layer->id = layerJson["id"];
            layer->name = layerJson["name"];
            layer->type = layerJson["type"];

            if (layerJson.contains("visible")) {
                layer->visible = layerJson["visible"];
            }

            if (layerJson.contains("opacity")) {
                layer->opacity = layerJson["opacity"];
            }

            // NUEVO: Procesar propiedades del layer
            if (layerJson.contains("properties")) {
                std::cout << "Layer '" << layer->name << "' tiene propiedades:" << std::endl;

                for (const auto& prop : layerJson["properties"]) {
                    std::string propName = prop["name"];
                    std::string propType = prop["type"];

                    std::cout << "  - " << propName << " (" << propType << ")";

                    if (propName == "to_map" && propType == "string") {
                        layer->teleportMap = prop["value"];
                        std::cout << " = \"" << layer->teleportMap << "\" *** TELEPORTE DE LAYER DETECTADO! ***";
                    }
                    else if (propName == "spawn_x" && propType == "float") {
                        layer->spawnX = prop["value"];
                        std::cout << " = " << layer->spawnX;
                    }
                    else if (propName == "spawn_y" && propType == "float") {
                        layer->spawnY = prop["value"];
                        std::cout << " = " << layer->spawnY;
                    }
                    else if (propType == "string") {
                        std::cout << " = \"" << prop["value"].get<std::string>() << "\"";
                    }

                    std::cout << std::endl;
                }
            }

            // Solo procesar tile layers
            if (layer->type == "tilelayer") {
                layer->width = layerJson["width"];
                layer->height = layerJson["height"];

                // Cargar datos de tiles
                const auto& data = layerJson["data"];
                layer->data.reserve(data.size());

                for (const auto& tileId : data) {
                    layer->data.push_back(tileId);
                }
            }

            layers.push_back(std::move(layer));
        }

        return true;
    }

    void renderLayer(const Layer& layer, SDL_Renderer* renderer, const Camera& camera) {
        int screenW = camera.GetScreenWidth();
        int screenH = camera.GetScreenHeight();

        // Configurar transparencia si es necesario
        if (layer.opacity < 1.0f) {
            // SDL3 maneja la transparencia a nivel de textura
        }

        // === CULLING BÁSICO: Calcular rango de tiles visibles ===
        SDL_FRect cameraBounds = camera.GetWorldBounds();

        // Calcular rango de tiles a renderizar con margen de seguridad
        int startX = std::max(0, static_cast<int>(cameraBounds.x / tilewidth) - 1);
        int endX = std::min(layer.width, static_cast<int>((cameraBounds.x + cameraBounds.w) / tilewidth) + 2);
        int startY = std::max(0, static_cast<int>(cameraBounds.y / tileheight) - 1);
        int endY = std::min(layer.height, static_cast<int>((cameraBounds.y + cameraBounds.h) / tileheight) + 2);

        // Debug: Imprimir información de culling
        /*static int debugCounter = 0;
        if (debugCounter % 300 == 0) {
            std::cout << "Culling - StartX: " << startX << ", EndX: " << endX
                << ", StartY: " << startY << ", EndY: " << endY
                << " (Total tiles: " << (endX - startX) * (endY - startY) << ")" << std::endl;
        }
        debugCounter++;*/

        // Solo iterar sobre tiles potencialmente visibles
        for (int y = startY; y < endY; y++) {
            for (int x = startX; x < endX; x++) {
                int tileId = layer.data[y * layer.width + x];
                if (tileId == 0) continue; // Tile vacío

                // Encontrar el tileset correcto
                Tileset* tileset = nullptr;
                for (int i = static_cast<int>(tilesets.size()) - 1; i >= 0; i--) {
                    if (tileId >= tilesets[i]->firstgid) {
                        tileset = tilesets[i].get();
                        break;
                    }
                }

                if (!tileset || !tileset->texture) continue;

                // Calcular posición del tile en el tileset
                int localId = tileId - tileset->firstgid;
                int srcX = (localId % tileset->columns) * tileset->tilewidth;
                int srcY = (localId / tileset->columns) * tileset->tileheight;

                // Posición en coordenadas del mundo
                SDL_FRect worldRect = {
                    static_cast<float>(x * tilewidth),
                    static_cast<float>(y * tileheight),
                    static_cast<float>(tilewidth),
                    static_cast<float>(tileheight)
                };

                // Transformar a coordenadas de pantalla
                SDL_FRect screenRectF = camera.Apply(worldRect);
                SDL_FRect screenRect = {
                    std::round(screenRectF.x),
                    std::round(screenRectF.y),
                    std::round(screenRectF.w),
                    std::round(screenRectF.h)
                };

                // === CULLING PRECISO: Verificar si el tile está realmente visible ===
                if (screenRect.x + screenRect.w < 0 ||           // Muy a la izquierda
                    screenRect.x > screenW ||                    // Muy a la derecha  
                    screenRect.y + screenRect.h < 0 ||           // Muy arriba
                    screenRect.y > screenH) {                    // Muy abajo
                    continue; // Tile no visible, saltar
                }

                SDL_FRect srcRect = {
                    static_cast<float>(srcX),
                    static_cast<float>(srcY),
                    static_cast<float>(tileset->tilewidth),
                    static_cast<float>(tileset->tileheight)
                };

                SDL_RenderTexture(renderer, tileset->texture, &srcRect, &screenRect);
            }
        }
    }
};