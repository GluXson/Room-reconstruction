#ifndef ROOM_H
#define ROOM_H

#include "core/GLCompat.h"
#include "Objects.h"

class Room {
private:
    float positionX, positionY, positionZ;
    SceneTextures textures;

    // animacje
    float wardrobeTimer;
    float doorAngle;
    float laptopTimer;
    float lidAngle;          // kąt otwarcia ekranu laptopa (0 = zamknięty)
    float windowTimer;
    float sashAngle;         // kąt otwarcia skrzydeł okna
    float handleTurn;        // obrót klamki 0..1

    bool lightingEnabled;
    bool hasStencil;

    void setupLighting();        // jednorazowa konfiguracja świateł i modelu oświetlenia
    void applyLights();          // pozycje świateł - co klatkę, po ustawieniu kamery
    void renderShell();          // podłoga, ściany z otworami okiennymi, listwy
    void renderOutdoorView();    // krajobraz widoczny tylko przez otwory okienne

public:
    Room(float x = 0.0f, float y = 0.0f, float z = 0.0f);
    ~Room();

    void render();
    void update(float deltaTime);
    void setPosition(float x, float y, float z);
    void enableRoomLighting(bool enable);
    bool isLightingEnabled() const { return lightingEnabled; }
};

#endif
