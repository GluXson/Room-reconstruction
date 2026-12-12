// ============================================================================
//  LAMPA PODŁOGOWA - podstawa, stalowa noga, oprawka, żarówka, druty i klosz.
//  Światło (GL_LIGHT1) ustawia Room::applyLights. Początek układu = podłoga.
// ============================================================================
#include "Objects.h"
#include "core/Geometry.h"
#include <vector>

using namespace geo;

namespace {

const float BASE_H = 0.025f;
const float STEM_TOP = 1.55f;
const float SOCKET_TOP = 1.62f;
const float SHADE_Y0 = 1.48f, SHADE_Y1 = 1.83f;
const float SHADE_R0 = 0.25f, SHADE_R1 = 0.16f;

void buildLamp(unsigned int steelTexture) {
    // podstawa i noga ze stali szczotkowanej
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, steelTexture);
    setMaterial(material(0.80f, 0.80f, 0.83f, 0.7f, 70.0f, 0.6f));
    frustum(0.17f, 0.15f, BASE_H, true, true, 48, 2.0f);
    glPushMatrix();
    glTranslatef(0.0f, BASE_H, 0.0f);
    cylinder(0.012f, STEM_TOP - BASE_H, false, true, 16, 2.0f);
    glPopMatrix();
    glDisable(GL_TEXTURE_2D);

    // oprawka
    setMaterial(material(0.15f, 0.15f, 0.17f, 0.4f, 40.0f, 0.8f));
    glPushMatrix();
    glTranslatef(0.0f, STEM_TOP, 0.0f);
    cylinder(0.022f, SOCKET_TOP - STEM_TOP, true, true, 20);
    glPopMatrix();

    // 4 druty od oprawki do górnej krawędzi klosza
    setMaterial(material(0.08f, 0.08f, 0.08f, 0.3f, 30.0f, 0.8f));
    for (int i = 0; i < 4; ++i) {
        float a = i * PI * 0.5f + PI * 0.25f;
        std::vector<Vec3> path;
        for (int k = 0; k <= 6; ++k) {
            float t = k / 6.0f;
            float r = 0.02f + (SHADE_R1 - 0.02f) * t;
            float y = SOCKET_TOP - 0.01f + (SHADE_Y1 - SOCKET_TOP + 0.01f) * t;
            path.push_back(Vec3(r * std::cos(a), y, r * std::sin(a)));
        }
        tube(path, 0.003f, 0.003f, 6);
    }

    // żarówka (świeci)
    setMaterial(withEmission(material(1.0f, 0.95f, 0.85f, 0.0f, 1.0f, 0.4f), 1.0f, 0.90f, 0.70f));
    glPushMatrix();
    glTranslatef(0.0f, layout::LAMP_BULB_H, 0.0f);
    sphere(0.035f, 12, 24);
    glPopMatrix();

    // klosz z tkaniny - otwarty z obu stron; środek świeci mocniej niż zewnętrzna strona
    Material outside = withEmission(material(0.95f, 0.88f, 0.72f, 0.05f, 8.0f, 0.7f), 0.30f, 0.24f, 0.14f);
    Material inside = withEmission(material(1.0f, 0.92f, 0.78f, 0.0f, 4.0f, 0.7f), 0.85f, 0.70f, 0.45f);
    setMaterial(outside, inside);
    glPushMatrix();
    glTranslatef(0.0f, SHADE_Y0, 0.0f);
    frustum(SHADE_R0, SHADE_R1, SHADE_Y1 - SHADE_Y0, false, false, 48);
    glPopMatrix();
    setMaterial(outside);
}

geo::CachedList lampList;

} // namespace

void renderFloorLamp(unsigned int steelTexture) {
    lampList.draw([steelTexture] { buildLamp(steelTexture); });
}
