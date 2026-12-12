// ============================================================================
//  BIURKO - blat 160 x 80 cm na wysokości 75 cm, metalowe nogi i rama.
//  Układ lokalny: początek na podłodze pod środkiem blatu, szerokość wzdłuż X.
// ============================================================================
#include "Objects.h"
#include "core/Geometry.h"

using namespace geo;

namespace {

const float WIDTH = 1.6f;
const float DEPTH = 0.8f;
const float TOP_T = 0.035f;
const float TOP_Y = layout::DESK_HEIGHT;      // górna powierzchnia blatu nad podłogą
const float LEG_R = 0.022f;
const float LEG_INSET = 0.07f;

void buildDesk(unsigned int countertopTexture) {
    const float hw = WIDTH * 0.5f, hd = DEPTH * 0.5f;

    // ---------- BLAT ----------
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, countertopTexture);
    setMaterial(material(0.95f, 0.95f, 0.95f, 0.30f, 40.0f, 0.75f));
    // wierzch: cała tekstura na blacie (proporcje słojów zachowane)
    rect({ -hw, TOP_Y, -hd }, { WIDTH, 0, 0 }, { 0, 0, DEPTH }, { 0, 1, 0 }, 0.0f, 0.0f, 1.0f, 0.75f);
    // krawędzie i spód
    box({ -hw, TOP_Y - TOP_T, -hd }, { hw, TOP_Y, hd }, 0.625f, ALL_FACES & ~POS_Y);
    glDisable(GL_TEXTURE_2D);

    // ---------- NOGI (czarny metal) ----------
    Material metal = material(0.08f, 0.08f, 0.09f, 0.6f, 70.0f, 0.8f);
    setMaterial(metal);
    const float legH = TOP_Y - TOP_T;
    const float lx = hw - LEG_INSET, lz = hd - LEG_INSET;
    const float pos[4][2] = { { -lx, -lz }, { lx, -lz }, { lx, lz }, { -lx, lz } };
    for (int i = 0; i < 4; ++i) {
        glPushMatrix();
        glTranslatef(pos[i][0], 0.0f, pos[i][1]);
        cylinder(LEG_R, legH, true, false, 20);
        // stopka
        cylinder(LEG_R * 1.25f, 0.012f, true, true, 20);
        glPopMatrix();
    }

    // ---------- RAMA pod blatem ----------
    const float fh = 0.045f, ft = 0.02f, fy = legH - fh;
    box({ -lx, fy, -lz - ft * 0.5f }, { lx, legH, -lz + ft * 0.5f });   // przód
    box({ -lx, fy, lz - ft * 0.5f }, { lx, legH, lz + ft * 0.5f });     // tył
    box({ -lx - ft * 0.5f, fy, -lz }, { -lx + ft * 0.5f, legH, lz });   // lewa
    box({ lx - ft * 0.5f, fy, -lz }, { lx + ft * 0.5f, legH, lz });     // prawa
}

geo::CachedList deskList;

} // namespace

void renderDesk(unsigned int countertopTexture) {
    deskList.draw([countertopTexture] { buildDesk(countertopTexture); });
}
