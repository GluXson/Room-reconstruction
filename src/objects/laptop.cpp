// ============================================================================
//  LAPTOP - podstawa z klawiaturą o prawidłowym układzie (QWERTY, 15 jednostek
//  szerokości w każdym rzędzie), touchpad, zawias i otwierana klapa z ekranem.
//
//  Układ lokalny: początek w środku spodu podstawy, przód (użytkownik) w +Z,
//  zawias z tyłu (-Z), prawa ręka użytkownika w +X.
// ============================================================================
#include "Objects.h"
#include "core/Geometry.h"
#include <algorithm>
#include <cstring>

using namespace geo;

namespace {

// --- wymiary (rzeczywisty laptop 15,6") ---
const float W = 0.360f;          // szerokość
const float D = 0.245f;          // głębokość podstawy
const float H = 0.018f;          // grubość podstawy
const float LID_T = 0.006f;      // grubość klapy

// --- klawiatura ---
const float U = 0.0185f;         // rozstaw klawiszy (1 jednostka = 18,5 mm)
const float GAP = 0.0035f;       // przerwa między klawiszami
const float KEY_H = 0.0014f;     // wysokość klawisza ponad pokładem
const float FN_ROW = 0.62f;      // rząd funkcyjny jest niższy (w jednostkach)
const float KB_WIDTH = 15.0f * U;
const float KB_BACK = -D * 0.5f + 0.022f;                 // tylna krawędź klawiatury
const float KB_FRONT = KB_BACK + (FN_ROW + 5.0f) * U;     // przednia krawędź klawiatury

// --- zawias / klapa ---
const float PIVOT_Y = H + KEY_H + 0.0006f;                // zamknięta klapa leży tuż nad klawiszami
const float PIVOT_Z = -D * 0.5f + 0.009f;
const float LID_LEN = D * 0.5f - PIVOT_Z - 0.001f;

struct Key { const char* label; float w; };

// Rzędy klawiatury - każdy ma dokładnie 15 jednostek szerokości.
const Key ROW_FN[] = { {"Esc",1}, {"F1",1}, {"F2",1}, {"F3",1}, {"F4",1}, {"F5",1}, {"F6",1}, {"F7",1},
                       {"F8",1}, {"F9",1}, {"F10",1}, {"F11",1}, {"F12",1}, {"Ins",1}, {"Del",1} };
const Key ROW_NUM[] = { {"`",1}, {"1",1}, {"2",1}, {"3",1}, {"4",1}, {"5",1}, {"6",1}, {"7",1}, {"8",1},
                        {"9",1}, {"0",1}, {"-",1}, {"=",1}, {"Bksp",2} };
const Key ROW_Q[] = { {"Tab",1.5f}, {"Q",1}, {"W",1}, {"E",1}, {"R",1}, {"T",1}, {"Y",1}, {"U",1}, {"I",1},
                      {"O",1}, {"P",1}, {"[",1}, {"]",1}, {"\\",1.5f} };
const Key ROW_A[] = { {"Caps",1.75f}, {"A",1}, {"S",1}, {"D",1}, {"F",1}, {"G",1}, {"H",1}, {"J",1}, {"K",1},
                      {"L",1}, {";",1}, {"'",1}, {"Enter",2.25f} };
const Key ROW_Z[] = { {"Shift",2.25f}, {"Z",1}, {"X",1}, {"C",1}, {"V",1}, {"B",1}, {"N",1}, {"M",1},
                      {",",1}, {".",1}, {"/",1}, {"Shift",2.75f} };
// ostatni rząd: strzałki góra/dół dzielą jedną kolumnę (pół wysokości) - oznaczone jako "UD"
const Key ROW_SPACE[] = { {"Ctrl",1.25f}, {"Fn",1}, {"Win",1.25f}, {"Alt",1.25f}, {"",5.25f}, {"AltGr",1},
                          {"Ctrl",1}, {"<",1}, {"UD",1}, {">",1} };

Material keyMaterial() { return material(0.07f, 0.07f, 0.08f, 0.15f, 30.0f, 0.8f); }
Material legendMaterial() {   // lekko podświetlone napisy
    return withEmission(material(0.80f, 0.82f, 0.85f, 0.0f, 1.0f, 0.6f), 0.22f, 0.24f, 0.27f);
}

// jeden klawisz: prostopadłościan + napis na górnej ściance
void keyCap(float cx, float cz, float wUnits, float dUnits, const char* label) {
    float hw = (wUnits * U - GAP) * 0.5f;
    float hd = (dUnits * U - GAP) * 0.5f;
    setMaterial(keyMaterial());
    box({ cx - hw, H, cz - hd }, { cx + hw, H + KEY_H, cz + hd }, 1.0f, ALL_FACES & ~NEG_Y);

    if (!label || !*label) return;
    // wysokość liter dopasowana do szerokości klawisza
    float cap = dUnits < 0.9f ? 0.0021f : 0.0031f;
    float maxW = 2.0f * hw * 0.78f;
    float w = textWidth(label, cap);
    if (w > maxW) cap *= maxW / w;

    setMaterial(legendMaterial());
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(-2.0f, -2.0f);
    glPushMatrix();
    glTranslatef(cx, H + KEY_H + 0.00005f, cz);
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);     // płaszczyzna tekstu XY -> górna ścianka klawisza, góra liter w stronę ekranu
    textCentered(label, cap, 0.0f, 0.0f);
    glPopMatrix();
    glDisable(GL_POLYGON_OFFSET_FILL);
}

void keyRow(const Key* keys, int count, float rowCenterZ, float rowDepth) {
    float x = -KB_WIDTH * 0.5f;
    for (int i = 0; i < count; ++i) {
        const Key& k = keys[i];
        float cx = x + k.w * U * 0.5f;
        if (std::strcmp(k.label, "UD") == 0) {
            // strzałki góra i dół: dwa klawisze o połowie wysokości jeden nad drugim
            keyCap(cx, rowCenterZ - rowDepth * U * 0.25f, k.w, rowDepth * 0.5f, "^");
            keyCap(cx, rowCenterZ + rowDepth * U * 0.25f, k.w, rowDepth * 0.5f, "v");
        }
        else {
            keyCap(cx, rowCenterZ, k.w, rowDepth, k.label);
        }
        x += k.w * U;
    }
}

void buildBase(unsigned int steelTexture) {
    // korpus z teksturą szczotkowanego aluminium
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, steelTexture);
    Material alu = material(0.85f, 0.85f, 0.87f, 0.55f, 60.0f, 0.65f);
    setMaterial(alu);
    // (przesunięcie: UV zaczyna się w narożniku, więc na wierzchu nie ma szwu tekstury)
    glPushMatrix();
    glTranslatef(-W * 0.5f, 0.0f, -D * 0.5f);
    box({ 0.0f, 0.0f, 0.0f }, { W, H, D }, 2.6f, ALL_FACES, 0.02f);
    glPopMatrix();
    glDisable(GL_TEXTURE_2D);

    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(-1.0f, -1.0f);

    // ciemna wnęka pod klawiaturą
    setMaterial(material(0.03f, 0.03f, 0.035f, 0.05f, 10.0f, 0.8f));
    rect({ -KB_WIDTH * 0.5f - 0.003f, H + 0.0001f, KB_BACK - 0.003f }, { KB_WIDTH + 0.006f, 0, 0 },
         { 0, 0, KB_FRONT - KB_BACK + 0.006f }, { 0, 1, 0 }, 0, 0, 1, 1, 0.02f);

    // touchpad
    const float tpW = 0.115f, tpD = 0.072f;
    const float tpZ = KB_FRONT + 0.012f;
    setMaterial(material(0.32f, 0.32f, 0.34f, 0.6f, 80.0f, 0.7f));
    rect({ -tpW * 0.5f, H + 0.0001f, tpZ }, { tpW, 0, 0 }, { 0, 0, tpD }, { 0, 1, 0 }, 0, 0, 1, 1, 0.01f);
    glDisable(GL_POLYGON_OFFSET_FILL);

    // klawisze, rząd po rzędzie (od tyłu do przodu)
    float z = KB_BACK + FN_ROW * U * 0.5f;
    keyRow(ROW_FN, sizeof(ROW_FN) / sizeof(Key), z, FN_ROW);
    z = KB_BACK + FN_ROW * U + 0.5f * U;
    keyRow(ROW_NUM, sizeof(ROW_NUM) / sizeof(Key), z, 1.0f);   z += U;
    keyRow(ROW_Q, sizeof(ROW_Q) / sizeof(Key), z, 1.0f);       z += U;
    keyRow(ROW_A, sizeof(ROW_A) / sizeof(Key), z, 1.0f);       z += U;
    keyRow(ROW_Z, sizeof(ROW_Z) / sizeof(Key), z, 1.0f);       z += U;
    keyRow(ROW_SPACE, sizeof(ROW_SPACE) / sizeof(Key), z, 1.0f);

    // zawias
    setMaterial(material(0.18f, 0.18f, 0.20f, 0.5f, 50.0f, 0.7f));
    glPushMatrix();
    glTranslatef(0.0f, PIVOT_Y, PIVOT_Z);
    cylinderX(0.0045f, -W * 0.5f + 0.03f, W * 0.5f - 0.03f, true, 16);
    glPopMatrix();
}

// Pulpit na ekranie (bez oświetlenia - ekran świeci sam)
void screenQuad(float x0, float y0, float x1, float y1, float z,
                float r0, float g0, float b0, float r1, float g1, float b1) {
    // gradient w pionie: (r0,g0,b0) na dole, (r1,g1,b1) na górze
    const int ny = 8;
    glBegin(GL_TRIANGLES);
    for (int j = 0; j < ny; ++j) {
        float t0 = (float)j / ny, t1 = (float)(j + 1) / ny;
        float ya = y0 + (y1 - y0) * t0, yb = y0 + (y1 - y0) * t1;
        float ca[3] = { r0 + (r1 - r0) * t0, g0 + (g1 - g0) * t0, b0 + (b1 - b0) * t0 };
        float cb[3] = { r0 + (r1 - r0) * t1, g0 + (g1 - g0) * t1, b0 + (b1 - b0) * t1 };
        glColor3fv(ca); glVertex3f(x0, ya, z);
        glColor3fv(ca); glVertex3f(x1, ya, z);
        glColor3fv(cb); glVertex3f(x1, yb, z);
        glColor3fv(ca); glVertex3f(x0, ya, z);
        glColor3fv(cb); glVertex3f(x1, yb, z);
        glColor3fv(cb); glVertex3f(x0, yb, z);
    }
    glEnd();
}

void buildLid(unsigned int steelTexture) {
    // Układ klapy: oś obrotu w początku, klapa wzdłuż +Y, ekran w płaszczyźnie z = 0 (normalna +Z)
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, steelTexture);
    setMaterial(material(0.85f, 0.85f, 0.87f, 0.55f, 60.0f, 0.65f));
    glPushMatrix();
    glTranslatef(-W * 0.5f, 0.0f, -LID_T);
    box({ 0.0f, 0.0f, 0.0f }, { W, LID_LEN, LID_T }, 2.6f, ALL_FACES & ~POS_Z, 0.02f);
    glPopMatrix();
    glDisable(GL_TEXTURE_2D);

    // ramka ekranu
    setMaterial(material(0.04f, 0.04f, 0.045f, 0.4f, 60.0f, 0.8f));
    rect({ -W * 0.5f, 0.0f, 0.0f }, { W, 0, 0 }, { 0, LID_LEN, 0 }, { 0, 0, 1 }, 0, 0, 1, 1, 0.02f);

    // matryca: włączony ekran z pulpitem
    const float sx0 = -W * 0.5f + 0.008f, sx1 = W * 0.5f - 0.008f;
    const float sy0 = 0.021f, sy1 = LID_LEN - 0.010f;
    // kolejne warstwy pulpitu leżą minimalnie przed sobą (z), żeby się nie przenikały
    glDisable(GL_LIGHTING);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(-1.0f, -1.0f);
    screenQuad(sx0, sy0, sx1, sy1, 0.0001f, 0.20f, 0.45f, 0.70f, 0.05f, 0.14f, 0.36f);                  // tapeta
    screenQuad(sx0, sy0, sx1, sy0 + 0.009f, 0.0002f, 0.06f, 0.06f, 0.08f, 0.09f, 0.09f, 0.11f);         // pasek zadań
    // dwa okna aplikacji (drugie częściowo zasłania pierwsze)
    screenQuad(sx0 + 0.030f, sy0 + 0.045f, sx0 + 0.180f, sy0 + 0.170f, 0.0002f, 0.86f, 0.87f, 0.90f, 0.93f, 0.94f, 0.96f);
    screenQuad(sx0 + 0.030f, sy0 + 0.160f, sx0 + 0.180f, sy0 + 0.170f, 0.0003f, 0.25f, 0.45f, 0.80f, 0.25f, 0.45f, 0.80f);
    screenQuad(sx0 + 0.150f, sy0 + 0.030f, sx0 + 0.300f, sy0 + 0.135f, 0.0004f, 0.18f, 0.19f, 0.22f, 0.22f, 0.23f, 0.26f);
    screenQuad(sx0 + 0.150f, sy0 + 0.125f, sx0 + 0.300f, sy0 + 0.135f, 0.0005f, 0.10f, 0.10f, 0.12f, 0.10f, 0.10f, 0.12f);
    glDisable(GL_POLYGON_OFFSET_FILL);
    glEnable(GL_LIGHTING);
}

geo::CachedList baseList, lidList;

} // namespace

void renderLaptop(float lidOpenDeg, unsigned int steelTexture) {
    baseList.draw([steelTexture] { buildBase(steelTexture); });

    // klapa obraca się wokół zawiasu; 0° = zamknięta (leży na klawiaturze)
    lidOpenDeg = std::max(0.0f, std::min(135.0f, lidOpenDeg));
    glPushMatrix();
    glTranslatef(0.0f, PIVOT_Y, PIVOT_Z);
    glRotatef(90.0f - lidOpenDeg, 1.0f, 0.0f, 0.0f);
    lidList.draw([steelTexture] { buildLid(steelTexture); });
    glPopMatrix();
}
