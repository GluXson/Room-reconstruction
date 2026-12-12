// ============================================================================
//  KOMODA - trzy szuflady po lewej, otwarta wnęka z półką po prawej.
//  Układ lokalny: początek na podłodze, przód w -Z.
// ============================================================================
#include "Objects.h"
#include "core/Geometry.h"

using namespace geo;

namespace {

const float W = 1.5f;
const float D = 0.5f;
const float LEG_H = 0.12f;
const float TOP_Y = layout::KOMODA_HEIGHT;
const float T = 0.018f;
const float DRAWER_W = W * 2.0f / 3.0f;
const float WOOD_TPM = 1.0f;

Material woodMat() { return material(0.95f, 0.95f, 0.95f, 0.18f, 24.0f, 0.75f); }

void buildKomoda(unsigned int woodTexture) {
    const float hw = W * 0.5f, hd = D * 0.5f;
    const float y0 = LEG_H, y1 = TOP_Y;
    const float divX = -hw + DRAWER_W;

    // ---------- KORPUS ----------
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, woodTexture);
    setMaterial(woodMat());
    box({ -hw, y1 - T, -hd }, { hw, y1, hd }, WOOD_TPM);                                      // blat
    box({ -hw + T, y0, -hd }, { hw - T, y0 + T, hd }, WOOD_TPM);                              // dno
    box({ -hw, y0, -hd }, { -hw + T, y1 - T, hd }, WOOD_TPM, ALL_FACES, 0.0f, true);          // lewy bok
    box({ hw - T, y0, -hd }, { hw, y1 - T, hd }, WOOD_TPM, ALL_FACES, 0.0f, true);            // prawy bok
    box({ -hw + T, y0 + T, hd - 0.008f }, { hw - T, y1 - T, hd }, WOOD_TPM);                  // plecy
    box({ divX - T * 0.5f, y0 + T, -hd }, { divX + T * 0.5f, y1 - T, hd - 0.008f }, WOOD_TPM, ALL_FACES, 0.0f, true); // przegroda
    // półka we wnęce
    const float midY = 0.5f * (y0 + y1);
    box({ divX + T * 0.5f, midY - T * 0.5f, -hd + 0.015f }, { hw - T, midY + T * 0.5f, hd - 0.008f }, WOOD_TPM);

    // ---------- FRONTY SZUFLAD ----------
    const float frontH = (y1 - T - (y0 + T)) / 3.0f;
    for (int d = 0; d < 3; ++d) {
        float fy0 = y0 + T + d * frontH + 0.002f;
        float fy1 = fy0 + frontH - 0.004f;
        box({ -hw + T + 0.002f, fy0, -hd - T }, { divX - T * 0.5f - 0.002f, fy1, -hd }, WOOD_TPM);
    }
    glDisable(GL_TEXTURE_2D);

    // ---------- UCHWYTY (relingi) ----------
    setMaterial(material(0.08f, 0.08f, 0.09f, 0.7f, 80.0f, 0.8f));
    const float cx = 0.5f * (-hw + T + divX - T * 0.5f);
    for (int d = 0; d < 3; ++d) {
        float cy = y0 + T + (d + 0.5f) * frontH;
        float zFace = -hd - T;
        glPushMatrix();
        glTranslatef(0.0f, cy, zFace - 0.03f);
        cylinderX(0.008f, cx - 0.10f, cx + 0.10f, true, 16);
        glPopMatrix();
        for (int k = 0; k < 2; ++k) {
            float x = cx + (k == 0 ? -0.08f : 0.08f);
            box({ x - 0.006f, cy - 0.006f, zFace - 0.03f }, { x + 0.006f, cy + 0.006f, zFace });
        }
    }

    // ---------- NÓŻKI ----------
    const float lx = hw - 0.06f, lz = hd - 0.06f;
    const float pos[4][2] = { { -lx, -lz }, { lx, -lz }, { lx, lz }, { -lx, lz } };
    for (int i = 0; i < 4; ++i) {
        glPushMatrix();
        glTranslatef(pos[i][0], 0.0f, pos[i][1]);
        frustum(0.018f, 0.026f, LEG_H, true, true, 16);
        glPopMatrix();
    }
}

geo::CachedList komodaList;

} // namespace

void renderKomoda(unsigned int woodTexture) {
    komodaList.draw([woodTexture] { buildKomoda(woodTexture); });
}
