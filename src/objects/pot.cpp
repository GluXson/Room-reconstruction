// ============================================================================
//  DONICZKA - ceramiczna bryła obrotowa (zewnętrzna ścianka, rant, wnętrze)
//  z ziemią. Początek układu = podłoga pod środkiem doniczki.
// ============================================================================
#include "Objects.h"
#include "core/Geometry.h"
#include <vector>

using namespace geo;

namespace {

void buildPot() {
    // profil (promień, wysokość): dno -> ścianka zewnętrzna -> rant -> ścianka wewnętrzna
    // powtórzony punkt = ostra krawędź
    std::vector<float> r = { 0.000f, 0.150f, 0.150f, 0.158f, 0.190f, 0.215f, 0.232f, 0.240f, 0.242f, 0.236f, 0.226f, 0.218f, 0.212f };
    std::vector<float> y = { 0.000f, 0.000f, 0.000f, 0.012f, 0.150f, 0.290f, 0.385f, 0.420f, 0.432f, 0.442f, 0.440f, 0.428f, 0.385f };

    Material ceramic = material(0.90f, 0.87f, 0.83f, 0.45f, 50.0f, 0.75f);   // szkliwiona ceramika
    setMaterial(ceramic);
    lathe(r, y, 48);

    // ziemia
    setMaterial(material(0.30f, 0.21f, 0.13f, 0.0f, 2.0f, 0.8f));
    disc(0.212f, 0.385f, true, 48);
}

geo::CachedList potList;

} // namespace

void renderPot() {
    potList.draw(buildPot);
}
