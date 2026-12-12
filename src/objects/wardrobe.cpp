// ============================================================================
//  SZAFA - korpus z płyt o grubości 18 mm, półki, nóżki i dwoje otwieranych
//  drzwi z uchwytami. Układ lokalny: początek na podłodze, przód w -Z.
// ============================================================================
#include "Objects.h"
#include "core/Geometry.h"

using namespace geo;

namespace {

const float W = 0.9f;            // szerokość
const float D = 0.5f;            // głębokość
const float BASE = 0.08f;        // wysokość nóżek
const float BODY_H = 2.0f;       // wysokość korpusu
const float T = 0.018f;          // grubość płyty
const float WOOD_TPM = 1.0f;

Material woodMat() { return material(0.95f, 0.95f, 0.95f, 0.18f, 24.0f, 0.75f); }

void buildBody(unsigned int woodTexture) {
    const float hw = W * 0.5f, hd = D * 0.5f;
    const float y0 = BASE, y1 = BASE + BODY_H;

    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, woodTexture);
    setMaterial(woodMat());

    box({ -hw, y0, -hd }, { -hw + T, y1, hd }, WOOD_TPM, ALL_FACES, 0.0f, true);       // lewy bok
    box({ hw - T, y0, -hd }, { hw, y1, hd }, WOOD_TPM, ALL_FACES, 0.0f, true);         // prawy bok
    box({ -hw + T, y1 - T, -hd }, { hw - T, y1, hd }, WOOD_TPM);                      // wieniec górny
    box({ -hw + T, y0, -hd }, { hw - T, y0 + T, hd }, WOOD_TPM);                      // wieniec dolny
    box({ -hw + T, y0 + T, hd - 0.008f }, { hw - T, y1 - T, hd }, WOOD_TPM, ALL_FACES, 0.0f, true);  // plecy

    // półki (jak w poprzedniej wersji - 4 poziomy)
    const float shelfY[4] = { 0.40f, 0.80f, 1.20f, 1.60f };
    for (float sy : shelfY)
        box({ -hw + T, y0 + sy, -hd + 0.03f }, { hw - T, y0 + sy + T, hd - 0.008f }, WOOD_TPM);
    glDisable(GL_TEXTURE_2D);

    // nóżki
    setMaterial(material(0.08f, 0.08f, 0.09f, 0.6f, 70.0f, 0.8f));
    const float lx = hw - 0.06f, lz = hd - 0.06f;
    const float pos[4][2] = { { -lx, -lz }, { lx, -lz }, { lx, lz }, { -lx, lz } };
    for (int i = 0; i < 4; ++i) {
        glPushMatrix();
        glTranslatef(pos[i][0], 0.0f, pos[i][1]);
        frustum(0.018f, 0.026f, BASE, true, true, 16);
        glPopMatrix();
    }
}

// Drzwi w pozycji zamkniętej; left = lewe skrzydło (zawias przy -X)
void buildDoor(unsigned int woodTexture, bool left) {
    const float hw = W * 0.5f, hd = D * 0.5f;
    const float x0 = left ? -hw : 0.0015f;
    const float x1 = left ? -0.0015f : hw;
    const float y0 = BASE + 0.003f, y1 = BASE + BODY_H - 0.003f;

    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, woodTexture);
    setMaterial(woodMat());
    box({ x0, y0, -hd - T }, { x1, y1, -hd }, WOOD_TPM, ALL_FACES, 0.0f, true);
    glDisable(GL_TEXTURE_2D);

    // pionowy uchwyt przy środkowej krawędzi
    setMaterial(material(0.08f, 0.08f, 0.09f, 0.7f, 80.0f, 0.8f));
    const float hx = left ? x1 - 0.045f : x0 + 0.045f;
    const float hyc = BASE + BODY_H * 0.5f;
    const float zFace = -hd - T;
    glPushMatrix();
    glTranslatef(hx, hyc - 0.15f, zFace - 0.032f);
    cylinder(0.009f, 0.30f, true, true, 16);                 // drążek
    glPopMatrix();
    for (int k = 0; k < 2; ++k) {                            // wsporniki
        float y = hyc + (k == 0 ? -0.12f : 0.12f);
        box({ hx - 0.006f, y - 0.006f, zFace - 0.032f }, { hx + 0.006f, y + 0.006f, zFace });
    }
}

geo::CachedList bodyList, leftDoorList, rightDoorList;

} // namespace

void renderWardrobe(unsigned int woodTexture, float doorAngle) {
    bodyList.draw([woodTexture] { buildBody(woodTexture); });

    const float hw = W * 0.5f, hd = D * 0.5f;
    // lewe drzwi - zawias w lewym przednim narożniku
    glPushMatrix();
    glTranslatef(-hw, 0.0f, -hd);
    glRotatef(doorAngle, 0.0f, 1.0f, 0.0f);
    glTranslatef(hw, 0.0f, hd);
    leftDoorList.draw([woodTexture] { buildDoor(woodTexture, true); });
    glPopMatrix();

    // prawe drzwi - zawias w prawym przednim narożniku
    glPushMatrix();
    glTranslatef(hw, 0.0f, -hd);
    glRotatef(-doorAngle, 0.0f, 1.0f, 0.0f);
    glTranslatef(-hw, 0.0f, hd);
    rightDoorList.draw([woodTexture] { buildDoor(woodTexture, false); });
    glPopMatrix();
}
