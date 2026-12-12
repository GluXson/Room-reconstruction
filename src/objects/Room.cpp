#include "Room.h"
#include "core/Assets.h"
#include "core/Geometry.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <vector>

using namespace geo;
using namespace layout;

namespace {

const float WALL_TPM = 0.5f;     // powtórzenia tekstury cegieł na metr (jak wcześniej: 2.5 na 5 m)
const float FLOOR_TPM = 0.6f;    // 3 powtórzenia na 5 m

geo::CachedList shellList;

float smooth(float t) {          // łagodny start i koniec ruchu
    t = std::max(0.0f, std::min(1.0f, t));
    return t * t * (3.0f - 2.0f * t);
}

// Otwory okienne w układzie (u = z, v = y) ściany z oknami
std::vector<Hole> windowHoles() {
    std::vector<Hole> h;
    for (int i = 0; i < WINDOW_COUNT; ++i) h.push_back({ windowLeft(i), windowRight(i), WIN_BOTTOM, WIN_TOP });
    return h;
}

std::vector<float> windowEdgesZ() {
    std::vector<float> e;
    for (int i = 0; i < WINDOW_COUNT; ++i) { e.push_back(windowLeft(i)); e.push_back(windowRight(i)); }
    return e;
}

void buildShell(const SceneTextures& tex) {
    const float OUTER = HALF + WALL_T;   // zewnętrzne lico muru (nie "OUT" - to makro w nagłówkach Windows)
    const std::vector<Hole> holes = windowHoles();
    const std::vector<float> winY = { WIN_BOTTOM, WIN_TOP };   // wspólne linie siatki wszystkich ścian
    const std::vector<float> winZ = windowEdgesZ();
    const Vec3 X(1, 0, 0), Y(0, 1, 0), Z(0, 0, 1);

    // ---------------- PODŁOGA ----------------
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, tex.floor);
    setMaterial(material(0.95f, 0.95f, 0.95f, 0.25f, 40.0f, 0.75f));
    gridPlane(Vec3(0, FLOOR_Y, 0), X, Z, Y, -HALF, HALF, -HALF, HALF, {}, {}, {}, FLOOR_TPM);

    // ---------------- ŚCIANY ----------------
    // Każda ściana to jedna siatka z wyciętymi otworami; linie siatki są wspólne dla
    // sąsiednich ścian (wielokrotności geo::gridStep + krawędzie okien) - bez szczelin.
    glBindTexture(GL_TEXTURE_2D, tex.wall);
    setMaterial(material(1.0f, 1.0f, 1.0f, 0.10f, 12.0f, 0.8f));

    // ściana z oknami: lico wewnętrzne i zewnętrzne (u = z, v = y)
    gridPlane(Vec3(HALF, 0, 0), Z, Y, -X, -HALF, HALF, FLOOR_Y, WALL_TOP, holes, {}, {}, WALL_TPM);
    gridPlane(Vec3(OUTER, 0, 0), Z, Y, X, -HALF, OUTER, FLOOR_Y, WALL_TOP, holes, {}, {}, WALL_TPM);

    // ościeża otworów okiennych (grubość muru)
    for (int i = 0; i < WINDOW_COUNT; ++i) {
        float zl = windowLeft(i), zr = windowRight(i);
        gridPlane(Vec3(0, 0, zl), X, Y, Z, HALF, OUTER, WIN_BOTTOM, WIN_TOP, {}, {}, {}, WALL_TPM);    // lewe
        gridPlane(Vec3(0, 0, zr), X, Y, -Z, HALF, OUTER, WIN_BOTTOM, WIN_TOP, {}, {}, {}, WALL_TPM);   // prawe
        gridPlane(Vec3(0, WIN_TOP, 0), X, Z, -Y, HALF, OUTER, zl, zr, {}, {}, {}, WALL_TPM);           // nadproże
        gridPlane(Vec3(0, WIN_BOTTOM, 0), X, Z, Y, HALF, OUTER, zl, zr, {}, {}, {}, WALL_TPM);         // dół
    }

    // tylna ściana (u = x, v = y)
    gridPlane(Vec3(0, 0, HALF), X, Y, -Z, -HALF, HALF, FLOOR_Y, WALL_TOP, {}, {}, winY, WALL_TPM);
    gridPlane(Vec3(0, 0, OUTER), X, Y, Z, -HALF, OUTER, FLOOR_Y, WALL_TOP, {}, {}, winY, WALL_TPM);

    // wierzch i czoła murów (widoczne, bo pokój jest pokazany w przekroju)
    gridPlane(Vec3(0, WALL_TOP, 0), X, Z, Y, HALF, OUTER, -HALF, OUTER, {}, {}, winZ, WALL_TPM);
    gridPlane(Vec3(0, WALL_TOP, 0), X, Z, Y, -HALF, HALF, HALF, OUTER, {}, {}, {}, WALL_TPM);
    gridPlane(Vec3(0, 0, -HALF), X, Y, -Z, HALF, OUTER, FLOOR_Y, WALL_TOP, {}, {}, winY, WALL_TPM);
    gridPlane(Vec3(-HALF, 0, 0), Z, Y, -X, HALF, OUTER, FLOOR_Y, WALL_TOP, {}, {}, winY, WALL_TPM);
    glDisable(GL_TEXTURE_2D);

    // ---------------- PŁYTA PODŁOGI (przekrój) ----------------
    setMaterial(material(0.32f, 0.31f, 0.30f, 0.05f, 8.0f, 0.8f));
    box({ -HALF, FLOOR_Y - FLOOR_T, -HALF }, { OUTER, FLOOR_Y, OUTER }, 1.0f, ALL_FACES & ~POS_Y, 0.25f);

    // ---------------- LISTWY PRZYPODŁOGOWE ----------------
    setMaterial(material(0.13f, 0.13f, 0.14f, 0.25f, 30.0f, 0.8f));
    const float sh = 0.07f, st = 0.015f;
    box({ HALF - st, FLOOR_Y, -HALF }, { HALF, FLOOR_Y + sh, HALF - st });
    box({ -HALF, FLOOR_Y, HALF - st }, { HALF, FLOOR_Y + sh, HALF });
}

} // namespace

Room::Room(float x, float y, float z)
    : positionX(x), positionY(y), positionZ(z),
      wardrobeTimer(0.0f), doorAngle(0.0f),
      laptopTimer(0.0f), lidAngle(110.0f),
      windowTimer(0.0f), sashAngle(0.0f), handleTurn(0.0f),
      lightingEnabled(true), hasStencil(false) {

    textures.floor = loadTexture("resources/textures/floor.jpg");
    // cegły są bardzo ciemne (średnio 35/255) - rozjaśniamy je, żeby było widać, jak pada światło
    textures.wall = loadTexture("resources/textures/wall.jpg", 2.0f);
    textures.countertop = loadTexture("resources/textures/countertop.jpg");
    textures.wood = loadTexture("resources/textures/wood.jpg");
    textures.steel = loadTexture("resources/textures/steel.jpg");

    GLint stencilBits = 0;
    glGetIntegerv(GL_STENCIL_BITS, &stencilBits);
    hasStencil = stencilBits > 0;

    setupLighting();
}

Room::~Room() {
    unsigned int all[] = { textures.floor, textures.wall, textures.countertop, textures.wood, textures.steel };
    for (unsigned int t : all)
        if (t != 0) glDeleteTextures(1, &t);
}

void Room::setupLighting() {
    glEnable(GL_LIGHTING);
    glEnable(GL_NORMALIZE);
    glDisable(GL_COLOR_MATERIAL);      // materiały ustawiamy jawnie (geo::setMaterial)
    glShadeModel(GL_SMOOTH);

    float globalAmbient[] = { 0.17f, 0.17f, 0.18f, 1.0f };
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, globalAmbient);
    glLightModeli(GL_LIGHT_MODEL_TWO_SIDE, GL_TRUE);
    glLightModeli(GL_LIGHT_MODEL_LOCAL_VIEWER, GL_TRUE);                         // poprawne odblaski
    glLightModeli(GL_LIGHT_MODEL_COLOR_CONTROL, GL_SEPARATE_SPECULAR_COLOR);     // odblask ponad teksturą
    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);

    float black[] = { 0.0f, 0.0f, 0.0f, 1.0f };

    // LIGHT0 - świecąca kula na komodzie (ciepłe światło)
    float bulbDiffuse[] = { 1.00f, 0.80f, 0.52f, 1.0f };
    float bulbSpecular[] = { 0.70f, 0.60f, 0.45f, 1.0f };
    glLightfv(GL_LIGHT0, GL_AMBIENT, black);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, bulbDiffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, bulbSpecular);
    glLightf(GL_LIGHT0, GL_CONSTANT_ATTENUATION, 0.55f);
    glLightf(GL_LIGHT0, GL_LINEAR_ATTENUATION, 0.30f);
    glLightf(GL_LIGHT0, GL_QUADRATIC_ATTENUATION, 0.22f);

    // LIGHT1 - lampa podłogowa (ciepłe światło spod klosza)
    float lampDiffuse[] = { 1.00f, 0.84f, 0.60f, 1.0f };
    float lampSpecular[] = { 0.70f, 0.62f, 0.48f, 1.0f };
    glLightfv(GL_LIGHT1, GL_AMBIENT, black);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, lampDiffuse);
    glLightfv(GL_LIGHT1, GL_SPECULAR, lampSpecular);
    glLightf(GL_LIGHT1, GL_CONSTANT_ATTENUATION, 0.55f);
    glLightf(GL_LIGHT1, GL_LINEAR_ATTENUATION, 0.28f);
    glLightf(GL_LIGHT1, GL_QUADRATIC_ATTENUATION, 0.20f);

    // LIGHT2 - chłodne światło dzienne wpadające przez okna (reflektor za ścianą)
    float dayDiffuse[] = { 0.62f, 0.68f, 0.80f, 1.0f };
    float daySpecular[] = { 0.35f, 0.38f, 0.45f, 1.0f };
    glLightfv(GL_LIGHT2, GL_AMBIENT, black);
    glLightfv(GL_LIGHT2, GL_DIFFUSE, dayDiffuse);
    glLightfv(GL_LIGHT2, GL_SPECULAR, daySpecular);
    glLightf(GL_LIGHT2, GL_SPOT_CUTOFF, 70.0f);
    glLightf(GL_LIGHT2, GL_SPOT_EXPONENT, 2.0f);
    glLightf(GL_LIGHT2, GL_CONSTANT_ATTENUATION, 0.9f);
    glLightf(GL_LIGHT2, GL_LINEAR_ATTENUATION, 0.10f);
    glLightf(GL_LIGHT2, GL_QUADRATIC_ATTENUATION, 0.03f);

    enableRoomLighting(lightingEnabled);
}

void Room::enableRoomLighting(bool enable) {
    lightingEnabled = enable;
    GLenum lights[] = { GL_LIGHT0, GL_LIGHT1, GL_LIGHT2 };
    if (enable) {
        glEnable(GL_LIGHTING);
        for (GLenum l : lights) glEnable(l);
    }
    else {
        glDisable(GL_LIGHTING);
        for (GLenum l : lights) glDisable(l);
    }
}

// Pozycje świateł muszą być podane PO ustawieniu kamery i PRZED rysowaniem
// geometrii - inaczej obiekty narysowane wcześniej używałyby pozycji z poprzedniej klatki.
void Room::applyLights() {
    float bulbPos[] = { BULB_X, BULB_CENTER_Y, BULB_Z, 1.0f };
    glLightfv(GL_LIGHT0, GL_POSITION, bulbPos);

    float lampPos[] = { LAMP_X, FLOOR_Y + LAMP_BULB_H, LAMP_Z, 1.0f };
    glLightfv(GL_LIGHT1, GL_POSITION, lampPos);

    // reflektor schowany w grubości muru nad oknami: oświetla tylko wnętrze, nie elewację
    float dayPos[] = { HALF + 0.12f, WIN_TOP + 0.10f, WIN_CENTER_Z, 1.0f };
    float dayDir[] = { -1.0f, -0.62f, 0.0f };
    glLightfv(GL_LIGHT2, GL_POSITION, dayPos);
    glLightfv(GL_LIGHT2, GL_SPOT_DIRECTION, dayDir);
}

void Room::renderShell() {
    shellList.draw([this] { buildShell(textures); });
}

// Krajobraz za oknem rysujemy tylko tam, gdzie widać otwór okienny (bufor szablonu),
// więc nie zasłania tła wokół pokoju pokazanego w przekroju.
void Room::renderOutdoorView() {
    if (!hasStencil) return;

    glClearStencil(0);
    glClear(GL_STENCIL_BUFFER_BIT);
    glEnable(GL_STENCIL_TEST);

    // 1) zaznacz widoczne fragmenty otworów okiennych
    glStencilFunc(GL_ALWAYS, 1, 0xFF);
    glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
    glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
    glDepthMask(GL_FALSE);
    glDisable(GL_LIGHTING);
    // otwory są "jednostronne": z zewnątrz budynku widać przez okno wnętrze pokoju, a nie niebo
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    renderWindowOpenings();
    glDisable(GL_CULL_FACE);

    // 2) narysuj niebo i krajobraz tylko w zaznaczonych miejscach
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glStencilFunc(GL_EQUAL, 1, 0xFF);
    glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);
    glDisable(GL_DEPTH_TEST);
    renderOutdoor();
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glDisable(GL_STENCIL_TEST);

    enableRoomLighting(lightingEnabled);
}

void Room::render() {
    glPushMatrix();
    glTranslatef(positionX, positionY, positionZ);

    // brak bufora szablonu: krajobraz jako tło całej sceny
    if (!hasStencil) {
        glDisable(GL_DEPTH_TEST);
        glDepthMask(GL_FALSE);
        renderOutdoor();
        glDepthMask(GL_TRUE);
        glEnable(GL_DEPTH_TEST);
        enableRoomLighting(lightingEnabled);
    }

    applyLights();
    glDisable(GL_BLEND);
    glColor3f(1.0f, 1.0f, 1.0f);

    // POKÓJ: podłoga, ściany z otworami, listwy
    renderShell();

    // OKNA (ramy, skrzydła, parapety)
    renderWindows(sashAngle, handleTurn);

    // DONICZKA + ROŚLINA (róg przy oknie)
    glPushMatrix();
    glTranslatef(2.0f, FLOOR_Y, 2.0f);
    renderPot();
    glRotatef(-20.0f, 0.0f, 1.0f, 0.0f);
    renderPlant();
    glPopMatrix();

    // BIURKO pod oknami
    glPushMatrix();
    glTranslatef(2.09f, FLOOR_Y, -0.5f);
    glRotatef(90.0f, 0.0f, 1.0f, 0.0f);
    renderDesk(textures.countertop);
    glPopMatrix();

    // LAPTOP na biurku, przodem do pokoju (lekko skręcony)
    glPushMatrix();
    glTranslatef(1.98f, FLOOR_Y + DESK_HEIGHT, -0.45f);
    glRotatef(-97.0f, 0.0f, 1.0f, 0.0f);
    renderLaptop(lidAngle, textures.steel);
    glPopMatrix();

    // SZAFA przy tylnej ścianie
    glPushMatrix();
    glTranslatef(-1.8f, FLOOR_Y, 2.23f);
    renderWardrobe(textures.wood, doorAngle);
    glPopMatrix();

    // KOMODA
    glPushMatrix();
    glTranslatef(-0.5f, FLOOR_Y, 2.23f);
    renderKomoda(textures.wood);
    glPopMatrix();

    // ŚWIECĄCA KULA na komodzie
    glPushMatrix();
    glTranslatef(BULB_X, FLOOR_Y + KOMODA_HEIGHT, BULB_Z);
    renderBulb();
    glPopMatrix();

    // LAMPA PODŁOGOWA
    glPushMatrix();
    glTranslatef(LAMP_X, FLOOR_Y, LAMP_Z);
    renderFloorLamp(textures.steel);
    glPopMatrix();

    // DYWAN
    glPushMatrix();
    glTranslatef(-0.3f, FLOOR_Y, -0.5f);
    renderCarpet();
    glPopMatrix();

    // WIDOK ZA OKNEM, potem przezroczyste szyby (zawsze na końcu)
    renderOutdoorView();
    renderWindowGlass(sashAngle);

    glPopMatrix();
}

void Room::update(float deltaTime) {
    // SZAFA - cykl 40 s: otwieranie, otwarta, zamykanie, zamknięta
    wardrobeTimer += deltaTime;
    float c = std::fmod(wardrobeTimer, 40.0f);
    if (c < 10.0f) doorAngle = 90.0f * smooth(c / 10.0f);
    else if (c < 20.0f) doorAngle = 90.0f;
    else if (c < 30.0f) doorAngle = 90.0f * (1.0f - smooth((c - 20.0f) / 10.0f));
    else doorAngle = 0.0f;

    // LAPTOP - cykl 32 s: otwarty, zamykanie, zamknięty, otwieranie
    const float LID_OPEN = 110.0f;
    laptopTimer += deltaTime;
    c = std::fmod(laptopTimer, 32.0f);
    if (c < 8.0f) lidAngle = LID_OPEN;
    else if (c < 16.0f) lidAngle = LID_OPEN * (1.0f - smooth((c - 8.0f) / 8.0f));
    else if (c < 24.0f) lidAngle = 0.0f;
    else lidAngle = LID_OPEN * smooth((c - 24.0f) / 8.0f);

    // OKNO - cykl 30 s: obrót klamki, otwieranie skrzydeł, otwarte, zamykanie, klamka w dół
    const float SASH_OPEN = 75.0f;
    windowTimer += deltaTime;
    c = std::fmod(windowTimer, 30.0f);
    if (c < 6.0f)       { handleTurn = 0.0f; sashAngle = 0.0f; }
    else if (c < 7.0f)  { handleTurn = smooth(c - 6.0f); sashAngle = 0.0f; }
    else if (c < 13.0f) { handleTurn = 1.0f; sashAngle = SASH_OPEN * smooth((c - 7.0f) / 6.0f); }
    else if (c < 21.0f) { handleTurn = 1.0f; sashAngle = SASH_OPEN; }
    else if (c < 27.0f) { handleTurn = 1.0f; sashAngle = SASH_OPEN * (1.0f - smooth((c - 21.0f) / 6.0f)); }
    else if (c < 28.0f) { handleTurn = 1.0f - smooth(c - 27.0f); sashAngle = 0.0f; }
    else                { handleTurn = 0.0f; sashAngle = 0.0f; }
}

void Room::setPosition(float x, float y, float z) {
    positionX = x;
    positionY = y;
    positionZ = z;
}
