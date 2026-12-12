// ============================================================================
//  ŚWIECĄCA KULA na komodzie. Samo światło (GL_LIGHT0) ustawia Room::applyLights,
//  tutaj rysujemy tylko jej wygląd. Początek układu = wierzch komody.
// ============================================================================
#include "Objects.h"
#include "core/Geometry.h"

using namespace geo;

namespace {

void buildBulb() {
    // podstawka
    setMaterial(material(0.20f, 0.20f, 0.23f, 0.5f, 50.0f, 0.8f));
    frustum(0.065f, 0.045f, 0.04f, true, true, 32);

    // klosz kuli - świeci sam (emisja), więc jest jasny niezależnie od świateł
    Material glow = withEmission(material(1.0f, 0.95f, 0.85f, 0.0f, 1.0f, 0.4f), 1.0f, 0.86f, 0.60f);
    setMaterial(glow);
    glPushMatrix();
    glTranslatef(0.0f, 0.04f + layout::BULB_RADIUS, 0.0f);
    sphere(layout::BULB_RADIUS, 24, 48);
    glPopMatrix();
}

geo::CachedList bulbList;

} // namespace

void renderBulb() {
    bulbList.draw(buildBulb);
}
