#pragma once
// Deklaracje funkcji rysujących obiekty pokoju oraz wspólne wymiary.
// Wszystkie współrzędne są w układzie pokoju (Room przesuwa cały układ).
#include "core/GLCompat.h"

namespace layout {
    // --- bryła pokoju ---
    constexpr float FLOOR_Y = -0.5f;     // poziom podłogi
    constexpr float WALL_TOP = 2.7f;     // górna krawędź ścian (pokój bez sufitu - przekrój)
    constexpr float HALF = 2.5f;         // połowa wymiaru wnętrza (wnętrze 5 x 5 m)
    constexpr float WALL_T = 0.20f;      // grubość ścian
    constexpr float FLOOR_T = 0.12f;     // grubość płyty podłogi

    // --- okna w prawej ścianie (x = HALF) ---
    constexpr int   WINDOW_COUNT = 2;
    constexpr float WIN_WIDTH = 1.0f;
    constexpr float WIN_GAP = 0.25f;                     // filarek między oknami
    constexpr float WIN_CENTER_Z = -0.4f;                // środek pary okien
    constexpr float WIN_BOTTOM = FLOOR_Y + 0.90f;        // parapet 90 cm nad podłogą
    constexpr float WIN_TOP = WIN_BOTTOM + 1.40f;        // wysokość otworu 140 cm

    inline float windowLeft(int i) {                     // mniejsze z
        return WIN_CENTER_Z - (2.0f * WIN_WIDTH + WIN_GAP) * 0.5f + i * (WIN_WIDTH + WIN_GAP);
    }
    inline float windowRight(int i) { return windowLeft(i) + WIN_WIDTH; }

    // --- meble ---
    constexpr float DESK_HEIGHT = 0.75f;                 // standardowe biurko
    constexpr float KOMODA_HEIGHT = 1.0f;

    // --- źródła światła (pozycje w układzie pokoju) ---
    constexpr float BULB_X = -0.05f, BULB_Z = 2.23f;
    constexpr float BULB_RADIUS = 0.11f;
    constexpr float BULB_CENTER_Y = FLOOR_Y + KOMODA_HEIGHT + 0.04f + BULB_RADIUS;

    constexpr float LAMP_X = 1.85f, LAMP_Z = -1.95f;
    constexpr float LAMP_BULB_H = 1.66f;                 // wysokość żarówki lampy nad podłogą
}

// Tekstury sceny (0 = brak, obiekt rysuje się wtedy samym kolorem)
struct SceneTextures {
    unsigned int floor = 0;
    unsigned int wall = 0;
    unsigned int countertop = 0;
    unsigned int wood = 0;
    unsigned int steel = 0;
};

// --- obiekty statyczne ---
void renderPlant();
void renderPot();
void renderCarpet();
void renderDesk(unsigned int countertopTexture);
void renderKomoda(unsigned int woodTexture);
void renderBulb();
void renderFloorLamp(unsigned int steelTexture);

// --- obiekty animowane ---
// lidOpenDeg: kąt między ekranem a podstawą (0 = zamknięty, ~110 = otwarty)
void renderLaptop(float lidOpenDeg, unsigned int steelTexture);
// doorAngle: 0 = zamknięte, 90 = otwarte
void renderWardrobe(unsigned int woodTexture, float doorAngle);

// --- okna ---
// sashAngle: kąt otwarcia skrzydeł (0..80), handleTurn: obrót klamki 0..1
void renderWindows(float sashAngle, float handleTurn);       // ramy, skrzydła, parapety (nieprzezroczyste)
void renderWindowGlass(float sashAngle);                     // szyby (przezroczyste, rysować na końcu)
void renderWindowOpenings();                                 // prostokąty otworów (do bufora szablonu)
void renderOutdoor();                                        // niebo i krajobraz za oknem
