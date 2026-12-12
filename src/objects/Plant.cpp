// ============================================================================
//  ROŚLINA - łodygi jako rurki wzdłuż krzywych Béziera i duże, wygięte liście
//  (powierzchnie parametryczne z gęstą siatką - światło układa się na nich
//  płynnie). Początek układu = podłoga pod środkiem doniczki.
// ============================================================================
#include "Objects.h"
#include "core/Geometry.h"
#include <algorithm>
#include <vector>

using namespace geo;

namespace {

const float SOIL_Y = 0.385f;

struct Stem {
    float azimuthDeg;   // kierunek (0 = +X, 90 = +Z)
    float height;       // wysokość nasady liścia nad ziemią
    float reach;        // odsunięcie nasady liścia od środka
    float leafLen;
    float leafHalfW;
    float liftDeg;      // początkowe uniesienie liścia
    float droopDeg;     // jak bardzo liść opada ku końcowi
};

// liście skierowane głównie do pokoju (ściany są po stronie +X i +Z)
const Stem STEMS[] = {
    { 200.0f, 0.95f, 0.20f, 0.42f, 0.17f, 40.0f, 75.0f },
    { 250.0f, 0.75f, 0.22f, 0.38f, 0.15f, 35.0f, 80.0f },
    { 160.0f, 0.62f, 0.24f, 0.36f, 0.14f, 30.0f, 85.0f },
    { 300.0f, 0.55f, 0.20f, 0.34f, 0.13f, 30.0f, 85.0f },
    { 225.0f, 0.40f, 0.18f, 0.30f, 0.12f, 25.0f, 70.0f },
    { 130.0f, 0.82f, 0.12f, 0.36f, 0.14f, 50.0f, 70.0f },
    { 330.0f, 0.85f, 0.10f, 0.36f, 0.14f, 50.0f, 70.0f },
    {  45.0f, 1.05f, 0.06f, 0.30f, 0.12f, 65.0f, 50.0f },
};

Vec3 bezier(const Vec3& a, const Vec3& b, const Vec3& c, float t) {
    float u = 1.0f - t;
    return a * (u * u) + b * (2.0f * u * t) + c * (t * t);
}

void buildPlant() {
    Material stemMat = material(0.26f, 0.46f, 0.18f, 0.10f, 20.0f, 0.7f);
    Material leafTop = material(0.14f, 0.42f, 0.14f, 0.35f, 40.0f, 0.7f);   // błyszcząca strona
    Material leafBottom = material(0.30f, 0.55f, 0.25f, 0.05f, 8.0f, 0.7f); // jaśniejszy spód

    for (const Stem& s : STEMS) {
        float a = s.azimuthDeg * PI / 180.0f;
        Vec3 out(std::cos(a), 0.0f, std::sin(a));
        Vec3 up(0.0f, 1.0f, 0.0f);
        Vec3 side(-std::sin(a), 0.0f, std::cos(a));

        // ---- łodyga ----
        Vec3 p0 = out * 0.04f + up * (SOIL_Y - 0.02f);
        Vec3 p1 = out * 0.06f + up * (SOIL_Y + s.height * 0.75f);
        Vec3 p2 = out * s.reach + up * (SOIL_Y + s.height);
        std::vector<Vec3> path;
        for (int k = 0; k <= 14; ++k) path.push_back(bezier(p0, p1, p2, k / 14.0f));
        setMaterial(stemMat);
        tube(path, 0.0075f, 0.0045f, 8, false, true);

        // ---- liść: wygięty nerw główny + szerokość w kształcie serca + lekko podwinięte brzegi ----
        const float phi0 = s.liftDeg * PI / 180.0f;
        const float k = std::max(0.01f, s.droopDeg * PI / 180.0f);
        const float L = s.leafLen, Wd = s.leafHalfW;
        auto leaf = [&](float u, float t) {
            float phi = phi0 - k * t;
            Vec3 mid = p2 + out * (L * (std::sin(phi0) - std::sin(phi)) / k)
                          + up * (L * (std::cos(phi) - std::cos(phi0)) / k);
            Vec3 tangent = out * std::cos(phi) + up * std::sin(phi);
            Vec3 normal = cross(side, tangent);
            float width = Wd * std::pow(std::sin(PI * std::pow(t, 0.75f)), 0.9f);
            float sv = 2.0f * u - 1.0f;
            return mid + side * (sv * width) + normal * (sv * sv * width * 0.25f);
        };
        setMaterial(leafTop, leafBottom);
        parametric(10, 18, leaf);
    }
    setMaterial(stemMat);
}

geo::CachedList plantList;

} // namespace

void renderPlant() {
    plantList.draw(buildPlant);
}
