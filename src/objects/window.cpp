// ============================================================================
//  Okna: ościeżnica, skrzydła (dwa otwierają się), klamki, szprosy, parapety,
//  szyby oraz widok za oknem (niebo, trawnik, drzewa, budynki).
//  Otwory w ścianie (z ościeżami) buduje Room.cpp - wymiary są w Objects.h.
// ============================================================================
#include "Objects.h"
#include "core/Geometry.h"
#include <algorithm>
#include <vector>

using namespace geo;
using namespace layout;

namespace {

// --- profile (metry) ---
const float FRAME_W = 0.055f;            // szerokość ościeżnicy
const float MULLION_W = 0.07f;           // słupek środkowy
const float FRAME_X0 = HALF + 0.06f;     // ościeżnica od strony pokoju
const float FRAME_X1 = HALF + 0.14f;     // ościeżnica od strony zewnętrznej
const float SASH_W = 0.06f;              // szerokość profilu skrzydła
const float SASH_X0 = HALF + 0.045f;     // skrzydło od strony pokoju (lekko wystaje przed ramę)
const float SASH_X1 = HALF + 0.12f;
const float GLASS_X = HALF + 0.085f;     // płaszczyzna szyby
const float SASH_LAP = 0.008f;           // skrzydło zachodzi na ramę (przylga) - brak szczelin na styku
const float EPS = 0.002f;                // elementy ramy lekko wnikają w sąsiednie

// "Światło" ramy = miejsce na jedno skrzydło
struct SashSlot {
    float z0, z1, y0, y1;
    bool hingeLeft;    // zawiasy po stronie mniejszego z
    bool opens;        // czy to skrzydło jest animowane
};

std::vector<SashSlot> sashSlots() {
    std::vector<SashSlot> s;
    for (int i = 0; i < WINDOW_COUNT; ++i) {
        float z0 = windowLeft(i) + FRAME_W, z1 = windowRight(i) - FRAME_W;
        float mid = 0.5f * (z0 + z1);
        float y0 = WIN_BOTTOM + FRAME_W, y1 = WIN_TOP - FRAME_W;
        // otwierają się skrajne skrzydła: lewe w pierwszym oknie, prawe w drugim
        s.push_back({ z0, mid - MULLION_W * 0.5f, y0, y1, true, i == 0 });
        s.push_back({ mid + MULLION_W * 0.5f, z1, y0, y1, false, i == WINDOW_COUNT - 1 });
    }
    return s;
}

// lekko chłodna biel - pod ciepłym światłem lamp wygląda na neutralnie białą
Material pvcWhite() { return material(0.90f, 0.93f, 0.98f, 0.30f, 40.0f, 0.85f); }

// Obrót skrzydła wokół pionowej osi zawiasów (od strony pokoju)
void applySashTransform(const SashSlot& s, float angleDeg) {
    if (!s.opens || angleDeg <= 0.0f) return;
    float hingeZ = s.hingeLeft ? s.z0 - SASH_LAP : s.z1 + SASH_LAP;
    float a = s.hingeLeft ? -angleDeg : angleDeg;   // zawsze do wnętrza pokoju (-X)
    glTranslatef(SASH_X0, 0.0f, hingeZ);
    glRotatef(a, 0.0f, 1.0f, 0.0f);
    glTranslatef(-SASH_X0, 0.0f, -hingeZ);
}

// Profil skrzydła + szpros (bez szyby i klamki), w pozycji zamkniętej
void buildSashFrame(const SashSlot& s) {
    setMaterial(pvcWhite());
    const float z0 = s.z0 - SASH_LAP, z1 = s.z1 + SASH_LAP, y0 = s.y0 - SASH_LAP, y1 = s.y1 + SASH_LAP;
    const float w = SASH_W + SASH_LAP;
    box({ SASH_X0, y0, z0 }, { SASH_X1, y0 + w, z1 });                                   // dół
    box({ SASH_X0, y1 - w, z0 }, { SASH_X1, y1, z1 });                                   // góra
    box({ SASH_X0, y0 + w - EPS, z0 }, { SASH_X1, y1 - w + EPS, z0 + w });               // lewy
    box({ SASH_X0, y0 + w - EPS, z1 - w }, { SASH_X1, y1 - w + EPS, z1 });               // prawy
    // poziomy szpros dzielący szybę (jak krzyżak w poprzedniej wersji)
    float ym = 0.5f * (s.y0 + s.y1);
    box({ GLASS_X - 0.012f, ym - 0.013f, s.z0 + SASH_W - EPS }, { GLASS_X + 0.012f, ym + 0.013f, s.z1 - SASH_W + EPS });
}

// Klamka: rozeta + dźwignia; turn 0 = w dół (zamknięte), 1 = poziomo (otwarte)
void drawHandle(const SashSlot& s, float turn) {
    float z = s.hingeLeft ? s.z1 - SASH_W * 0.5f : s.z0 + SASH_W * 0.5f;
    float y = 0.5f * (s.y0 + s.y1) - 0.12f;
    Material metal = material(0.85f, 0.85f, 0.86f, 0.7f, 70.0f, 0.6f);
    setMaterial(metal);
    glPushMatrix();
    glTranslatef(SASH_X0, y, z);
    box({ -0.010f, -0.035f, -0.016f }, { 0.0f, 0.035f, 0.016f });                        // rozeta
    glTranslatef(-0.010f, 0.0f, 0.0f);
    cylinderX(0.007f, -0.014f, 0.0f, true, 12);                                          // trzpień
    glRotatef((s.hingeLeft ? 90.0f : -90.0f) * turn, 1.0f, 0.0f, 0.0f);
    box({ -0.024f, -0.115f, -0.008f }, { -0.012f, 0.006f, 0.008f });                     // dźwignia
    glPopMatrix();
}

void buildFrames() {
    Material white = pvcWhite();
    setMaterial(white);
    for (int i = 0; i < WINDOW_COUNT; ++i) {
        float zl = windowLeft(i), zr = windowRight(i);
        float mid = 0.5f * (zl + zr);
        box({ FRAME_X0, WIN_BOTTOM, zl }, { FRAME_X1, WIN_TOP, zl + FRAME_W });                       // lewy bok
        box({ FRAME_X0, WIN_BOTTOM, zr - FRAME_W }, { FRAME_X1, WIN_TOP, zr });                       // prawy bok
        box({ FRAME_X0, WIN_TOP - FRAME_W, zl + FRAME_W - EPS }, { FRAME_X1, WIN_TOP, zr - FRAME_W + EPS });      // nadproże
        box({ FRAME_X0, WIN_BOTTOM, zl + FRAME_W - EPS }, { FRAME_X1, WIN_BOTTOM + FRAME_W, zr - FRAME_W + EPS }); // dół
        box({ FRAME_X0, WIN_BOTTOM + FRAME_W - EPS, mid - MULLION_W * 0.5f },
            { FRAME_X1, WIN_TOP - FRAME_W + EPS, mid + MULLION_W * 0.5f });                                       // słupek
    }

    // parapet wewnętrzny (wspólny dla obu okien, wystaje 22 cm do pokoju)
    Material sill = material(0.90f, 0.89f, 0.86f, 0.45f, 60.0f, 0.75f);
    setMaterial(sill);
    // (wierzch 4 mm nad dolnym ościeżem - bez migotania współpłaszczyznowych ścianek)
    box({ HALF - 0.22f, WIN_BOTTOM - 0.031f, windowLeft(0) - 0.07f },
        { FRAME_X0, WIN_BOTTOM + 0.004f, windowRight(WINDOW_COUNT - 1) + 0.07f });

    // parapety zewnętrzne (blacha, lekko pochylone na zewnątrz)
    Material tin = material(0.55f, 0.56f, 0.58f, 0.5f, 50.0f, 0.7f);
    setMaterial(tin);
    for (int i = 0; i < WINDOW_COUNT; ++i) {
        glPushMatrix();
        glTranslatef(FRAME_X1, WIN_BOTTOM + 0.004f, 0.0f);
        glRotatef(-6.0f, 0.0f, 0.0f, 1.0f);
        box({ 0.0f, -0.010f, windowLeft(i) - 0.03f }, { HALF + WALL_T + 0.06f - FRAME_X1, 0.0f, windowRight(i) + 0.03f });
        glPopMatrix();
    }

    // skrzydła stałe (nieotwierane) razem z klamkami
    for (const SashSlot& s : sashSlots()) {
        if (s.opens) continue;
        buildSashFrame(s);
        drawHandle(s, 0.0f);
    }
}

// --- widok za oknem ---
const Vec3 OUT_CENTER(HALF, WIN_BOTTOM, WIN_CENTER_Z);
const float SKY_R = 40.0f;
const float GROUND_Y = FLOOR_Y - 3.5f;   // pokój jest na pierwszym piętrze

void skyColor(float elev, float& r, float& g, float& b) {
    // elev w radianach: 0 = horyzont, PI/2 = zenit
    float t = std::max(0.0f, std::min(1.0f, elev / (PI * 0.5f)));
    t = std::sqrt(t);
    r = 0.86f + (0.32f - 0.86f) * t;
    g = 0.91f + (0.53f - 0.91f) * t;
    b = 0.96f + (0.86f - 0.96f) * t;
}

void buildOutdoor() {
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);

    // kopuła nieba z gradientem (trójkąty z kolorem w wierzchołkach)
    const int slices = 64, stacks = 24;
    const float elevMin = -0.35f;              // trochę poniżej horyzontu, ziemia przykryje resztę
    auto skyVertex = [&](int i, int j) {
        float elev = elevMin + (PI * 0.5f - elevMin) * i / stacks;
        float az = 2.0f * PI * j / slices;
        float r, g, b;
        skyColor(elev, r, g, b);
        // jaśniejsza poświata wokół słońca
        Vec3 dir(std::cos(elev) * std::cos(az), std::sin(elev), std::cos(elev) * std::sin(az));
        Vec3 sun = normalize(Vec3(0.85f, 0.45f, -0.35f));
        float glow = std::pow(std::max(0.0f, dot(dir, sun)), 24.0f);
        glColor3f(std::min(1.0f, r + glow * 0.5f), std::min(1.0f, g + glow * 0.45f), std::min(1.0f, b + glow * 0.3f));
        Vec3 p = OUT_CENTER + dir * SKY_R;
        glVertex3f(p.x, p.y, p.z);
    };
    glBegin(GL_TRIANGLES);
    for (int i = 0; i < stacks; ++i)
        for (int j = 0; j < slices; ++j) {
            skyVertex(i, j); skyVertex(i + 1, j); skyVertex(i + 1, j + 1);
            skyVertex(i, j); skyVertex(i + 1, j + 1); skyVertex(i, j + 1);
        }
    glEnd();

    // tarcza słońca
    {
        Vec3 sun = normalize(Vec3(0.85f, 0.45f, -0.35f));
        Vec3 c = OUT_CENTER + sun * (SKY_R * 0.95f);
        Vec3 u = normalize(cross(sun, Vec3(0, 1, 0))), v = cross(u, sun);
        const int n = 32;
        const float rad = 1.1f;
        glBegin(GL_TRIANGLES);
        for (int k = 0; k < n; ++k) {
            float a0 = 2 * PI * k / n, a1 = 2 * PI * (k + 1) / n;
            Vec3 p0 = c + (u * std::cos(a0) + v * std::sin(a0)) * rad;
            Vec3 p1 = c + (u * std::cos(a1) + v * std::sin(a1)) * rad;
            glColor3f(1.0f, 0.98f, 0.9f);
            glVertex3f(c.x, c.y, c.z);
            glVertex3f(p0.x, p0.y, p0.z);
            glVertex3f(p1.x, p1.y, p1.z);
        }
        glEnd();
    }

    // trawnik: siatka biegunowa, kolor przechodzi w mgiełkę przy horyzoncie
    {
        const int rings = 24, seg = 64;
        auto gv = [&](int k, int j) {
            float r = SKY_R * 1.2f * std::pow((float)k / rings, 1.5f);
            float a = 2.0f * PI * j / seg;
            float t = std::min(1.0f, r / (SKY_R * 1.2f));
            float hr, hg, hb;
            skyColor(0.0f, hr, hg, hb);
            float cr = 0.30f + (hr * 0.75f - 0.30f) * t;
            float cg = 0.45f + (hg * 0.80f - 0.45f) * t;
            float cb = 0.22f + (hb * 0.75f - 0.22f) * t;
            glColor3f(cr, cg, cb);
            glVertex3f(OUT_CENTER.x + r * std::cos(a), GROUND_Y, OUT_CENTER.z + r * std::sin(a));
        };
        glBegin(GL_TRIANGLES);
        for (int k = 0; k < rings; ++k)
            for (int j = 0; j < seg; ++j) {
                gv(k, j); gv(k + 1, j); gv(k + 1, j + 1);
                if (k > 0) { gv(k, j); gv(k + 1, j + 1); gv(k, j + 1); }
            }
        glEnd();
    }

    // drzewa i budynki oświetlone "słońcem" (osobne światło GL_LIGHT3), z mgłą
    glEnable(GL_LIGHTING);
    glDisable(GL_LIGHT0);
    glDisable(GL_LIGHT1);
    glDisable(GL_LIGHT2);
    glEnable(GL_LIGHT3);
    float sunDir[] = { 0.85f, 0.45f, -0.35f, 0.0f };
    float sunCol[] = { 1.0f, 0.95f, 0.85f, 1.0f };
    float sunAmb[] = { 0.35f, 0.38f, 0.42f, 1.0f };
    float zero[] = { 0, 0, 0, 1 };
    glLightfv(GL_LIGHT3, GL_POSITION, sunDir);
    glLightfv(GL_LIGHT3, GL_DIFFUSE, sunCol);
    glLightfv(GL_LIGHT3, GL_AMBIENT, sunAmb);
    glLightfv(GL_LIGHT3, GL_SPECULAR, zero);

    float fogCol[4];
    skyColor(0.02f, fogCol[0], fogCol[1], fogCol[2]);
    fogCol[3] = 1.0f;
    glEnable(GL_FOG);
    glFogi(GL_FOG_MODE, GL_LINEAR);
    glFogfv(GL_FOG_COLOR, fogCol);
    glFogf(GL_FOG_START, 8.0f);
    glFogf(GL_FOG_END, 70.0f);

    // przy wyłączonym teście głębokości rysujemy od najdalszych (algorytm malarza)
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);

    // pasmo łagodnych wzgórz na horyzoncie (kolor już "zamglony")
    {
        glDisable(GL_LIGHTING);
        const int n = 96;
        const float rh = SKY_R * 0.95f;
        float hr, hg, hb;
        skyColor(0.0f, hr, hg, hb);
        glBegin(GL_TRIANGLES);
        for (int j = 0; j < n; ++j) {
            float a0 = 2.0f * PI * j / n, a1 = 2.0f * PI * (j + 1) / n;
            auto height = [](float a) { return 2.6f + 1.6f * std::sin(3.0f * a) + 1.0f * std::sin(7.0f * a + 1.3f); };
            Vec3 b0 = OUT_CENTER + Vec3(rh * std::cos(a0), GROUND_Y - OUT_CENTER.y, rh * std::sin(a0));
            Vec3 b1 = OUT_CENTER + Vec3(rh * std::cos(a1), GROUND_Y - OUT_CENTER.y, rh * std::sin(a1));
            Vec3 t0 = b0 + Vec3(0.0f, height(a0), 0.0f);
            Vec3 t1 = b1 + Vec3(0.0f, height(a1), 0.0f);
            float base[3] = { 0.42f * 0.5f + hr * 0.5f, 0.55f * 0.5f + hg * 0.5f, 0.42f * 0.5f + hb * 0.5f };
            float top[3] = { 0.50f * 0.4f + hr * 0.6f, 0.62f * 0.4f + hg * 0.6f, 0.52f * 0.4f + hb * 0.6f };
            glColor3fv(base); glVertex3f(b0.x, b0.y, b0.z);
            glColor3fv(base); glVertex3f(b1.x, b1.y, b1.z);
            glColor3fv(top);  glVertex3f(t1.x, t1.y, t1.z);
            glColor3fv(base); glVertex3f(b0.x, b0.y, b0.z);
            glColor3fv(top);  glVertex3f(t1.x, t1.y, t1.z);
            glColor3fv(top);  glVertex3f(t0.x, t0.y, t0.z);
        }
        glEnd();
        glEnable(GL_LIGHTING);
    }

    // drzewa: świerki (dwa stożki) i drzewa liściaste (kula na pniu), od najdalszych
    struct Tree { float x, z, h, r; bool spruce; };
    const Tree trees[] = {
        { 30.0f, -16.0f, 8.0f, 2.4f, true },  { 29.0f, 12.0f, 7.0f, 2.8f, false }, { 27.0f, -4.0f, 9.0f, 2.6f, true },
        { 25.0f, 20.0f, 6.5f, 2.2f, true },   { 23.0f, 4.0f, 6.0f, 2.6f, false },  { 21.0f, -11.0f, 6.5f, 2.5f, false },
        { 18.0f, 9.5f, 7.0f, 2.0f, true },    { 16.0f, -2.0f, 5.5f, 2.2f, false }, { 14.0f, -14.0f, 6.0f, 1.8f, true },
    };
    Material bark = material(0.36f, 0.26f, 0.17f, 0.0f, 1.0f, 0.8f);
    Material needles = material(0.17f, 0.36f, 0.20f, 0.0f, 1.0f, 0.8f);
    Material foliage = material(0.30f, 0.50f, 0.20f, 0.0f, 1.0f, 0.8f);
    for (const Tree& t : trees) {
        glPushMatrix();
        glTranslatef(OUT_CENTER.x + t.x, GROUND_Y, OUT_CENTER.z + t.z);
        setMaterial(bark);
        cylinder(t.r * 0.11f, t.h * 0.45f, false, false, 10);
        if (t.spruce) {
            setMaterial(needles);
            glTranslatef(0.0f, t.h * 0.18f, 0.0f);
            frustum(t.r, 0.0f, t.h * 0.55f, true, false, 16);
            glTranslatef(0.0f, t.h * 0.30f, 0.0f);
            frustum(t.r * 0.72f, 0.0f, t.h * 0.52f, true, false, 16);
        }
        else {
            setMaterial(foliage);
            glTranslatef(0.0f, t.h * 0.62f, 0.0f);
            glScalef(1.0f, 0.85f, 1.0f);
            sphere(t.r, 10, 16);
        }
        glPopMatrix();
    }

    glDisable(GL_CULL_FACE);
    glDisable(GL_FOG);
    glDisable(GL_LIGHT3);
    glEnable(GL_LIGHT0);
    glEnable(GL_LIGHT1);
    glEnable(GL_LIGHT2);
}

geo::CachedList framesList, sashList[2 * WINDOW_COUNT], openingsList, outdoorList, glassList[2 * WINDOW_COUNT];

} // namespace

void renderWindows(float sashAngle, float handleTurn) {
    glDisable(GL_TEXTURE_2D);
    framesList.draw(buildFrames);

    std::vector<SashSlot> slots = sashSlots();
    for (size_t i = 0; i < slots.size(); ++i) {
        const SashSlot& s = slots[i];
        if (!s.opens) continue;
        glPushMatrix();
        applySashTransform(s, sashAngle);
        sashList[i].draw([&] { buildSashFrame(s); });
        drawHandle(s, handleTurn);
        glPopMatrix();
    }
}

void renderWindowGlass(float sashAngle) {
    // szyby: lekko niebieskie, półprzezroczyste, z odblaskami lamp (światło włączone)
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);

    Material glass = withAlpha(material(0.55f, 0.68f, 0.75f, 0.9f, 110.0f, 0.3f), 0.16f);
    setMaterial(glass);

    std::vector<SashSlot> slots = sashSlots();
    for (size_t i = 0; i < slots.size(); ++i) {
        const SashSlot& s = slots[i];
        glPushMatrix();
        applySashTransform(s, sashAngle);
        glassList[i].draw([&] {
            float m = SASH_W - 0.01f;   // brzeg szyby schowany w profilu
            rect({ GLASS_X, s.y0 + m, s.z0 + m }, { 0, 0, (s.z1 - s.z0) - 2 * m }, { 0, (s.y1 - s.y0) - 2 * m, 0 },
                 { -1, 0, 0 });
        });
        glPopMatrix();
    }

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

void renderWindowOpenings() {
    openingsList.draw([] {
        for (int i = 0; i < WINDOW_COUNT; ++i) {
            float zl = windowLeft(i), zr = windowRight(i);
            rect({ HALF + WALL_T, WIN_BOTTOM, zl }, { 0, 0, zr - zl }, { 0, WIN_TOP - WIN_BOTTOM, 0 }, { -1, 0, 0 },
                 0, 0, 1, 1, 1.0f);
        }
    });
}

void renderOutdoor() {
    outdoorList.draw(buildOutdoor);
}
