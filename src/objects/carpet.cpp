// ============================================================================
//  DYWAN - okrągły, grubości 12 mm, z medalionem i obszyciem.
//  Każdy pierścień to siatka biegunowa o równej gęstości (zamiast jednego
//  wachlarza z 64 długich trójkątów, przy którym światło nie miało szans).
//  Początek układu = podłoga pod środkiem dywanu.
// ============================================================================
#include "Objects.h"
#include "core/Geometry.h"

using namespace geo;

namespace {

const float R = 1.04f;
const float THICK = 0.012f;
const int SEG = 96;

void buildCarpet() {
    struct Ring { float r0, r1; float r, g, b; };
    const Ring rings[] = {
        { 0.00f, 0.30f, 0.60f, 0.07f, 0.08f },   // medalion
        { 0.30f, 0.33f, 0.78f, 0.58f, 0.28f },   // złota linia
        { 0.33f, 0.85f, 0.74f, 0.10f, 0.10f },   // pole główne
        { 0.85f, 0.88f, 0.78f, 0.58f, 0.28f },   // złota linia
        { 0.88f, 0.98f, 0.45f, 0.05f, 0.06f },   // ciemna bordiura
        { 0.98f, R,     0.56f, 0.07f, 0.07f },   // obszycie
    };
    for (const Ring& rg : rings) {
        setMaterial(material(rg.r, rg.g, rg.b, 0.0f, 2.0f, 0.75f));
        annulus(rg.r0, rg.r1, THICK, true, SEG);
    }
    // boczna krawędź
    setMaterial(material(0.50f, 0.06f, 0.06f, 0.0f, 2.0f, 0.75f));
    cylinder(R, THICK, false, false, SEG);
}

geo::CachedList carpetList;

} // namespace

void renderCarpet() {
    carpetList.draw(buildCarpet);
}
