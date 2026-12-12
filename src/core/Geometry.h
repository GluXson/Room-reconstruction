#pragma once
// ============================================================================
//  Geometry - wspólne narzędzia do budowania siatek WYŁĄCZNIE z trójkątów.
//
//  Najważniejsze zasady:
//   * każdy prymityw rysowany jest jako GL_TRIANGLES (żadnych GL_QUADS,
//     GL_QUAD_STRIP, GL_TRIANGLE_FAN),
//   * duże powierzchnie są gęsto dzielone (patrz geo::gridStep). Stały potok
//     OpenGL liczy oświetlenie tylko w wierzchołkach (cieniowanie Gourauda),
//     więc ściana z 4 wierzchołków "widzi" lampę tylko w narożnikach.
//     Dopiero siatka co kilka centymetrów daje poprawny spadek światła
//     i odblaski,
//   * kolejność wierzchołków każdego trójkąta jest automatycznie ustawiana
//     przeciwnie do ruchu wskazówek zegara względem normalnej, dzięki czemu
//     dwustronne oświetlenie (GL_LIGHT_MODEL_TWO_SIDE) działa poprawnie.
// ============================================================================
#include "GLCompat.h"
#include <cmath>
#include <functional>
#include <vector>

namespace geo {

constexpr float PI = 3.14159265358979f;

// ----------------------------------------------------------------------------
//  Wektor 3D
// ----------------------------------------------------------------------------
struct Vec3 {
    float x = 0.0f, y = 0.0f, z = 0.0f;
    Vec3() = default;
    Vec3(float x_, float y_, float z_) : x(x_), y(y_), z(z_) {}
};

inline Vec3 operator+(const Vec3& a, const Vec3& b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
inline Vec3 operator-(const Vec3& a, const Vec3& b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
inline Vec3 operator-(const Vec3& a) { return { -a.x, -a.y, -a.z }; }
inline Vec3 operator*(const Vec3& a, float s) { return { a.x * s, a.y * s, a.z * s }; }
inline Vec3 operator*(float s, const Vec3& a) { return { a.x * s, a.y * s, a.z * s }; }
inline float dot(const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec3 cross(const Vec3& a, const Vec3& b) {
    return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x };
}
inline float length(const Vec3& a) { return std::sqrt(dot(a, a)); }
inline Vec3 normalize(const Vec3& a) {
    float l = length(a);
    return l > 1e-12f ? a * (1.0f / l) : Vec3(0.0f, 1.0f, 0.0f);
}
inline Vec3 lerp(const Vec3& a, const Vec3& b, float t) { return a + (b - a) * t; }

struct Vertex {
    Vec3 p;            // pozycja
    Vec3 n;            // normalna
    float u = 0.0f;    // współrzędne tekstury
    float v = 0.0f;
};

// ----------------------------------------------------------------------------
//  Gęstość siatki
// ----------------------------------------------------------------------------
extern float gridStep;            // maks. bok komórki siatki [m] (domyślnie 5 cm)
extern long long triangleCount;   // licznik zbudowanych trójkątów (statystyka)
int divisions(float length, float step = 0.0f, int minDiv = 1);
int segmentsForRadius(float radius, int minSeg = 16, int maxSeg = 96);

// ----------------------------------------------------------------------------
//  Materiały (zawsze GL_FRONT_AND_BACK, bez GL_COLOR_MATERIAL)
// ----------------------------------------------------------------------------
struct Material {
    float ambient[4];
    float diffuse[4];
    float specular[4];
    float emission[4];
    float shininess;
};

// kolor rozproszony r,g,b; ambient = kolor * ambientFactor
Material material(float r, float g, float b, float specular = 0.05f, float shininess = 16.0f,
                  float ambientFactor = 0.7f);
Material withEmission(Material m, float r, float g, float b);
Material withAlpha(Material m, float alpha);
void setMaterial(const Material& m);
void setMaterial(const Material& front, const Material& back);

// ----------------------------------------------------------------------------
//  Emisja trójkątów (niski poziom)
// ----------------------------------------------------------------------------
void begin();                                     // glBegin(GL_TRIANGLES)
void end();                                       // glEnd()
void triangle(const Vertex& a, const Vertex& b, const Vertex& c);

// ----------------------------------------------------------------------------
//  Prymitywy - każdy sam otwiera i zamyka glBegin(GL_TRIANGLES)
// ----------------------------------------------------------------------------

// Równoległobok origin + s*U + t*V (s,t w [0,1]) podzielony na siatkę trójkątów.
void rect(const Vec3& origin, const Vec3& U, const Vec3& V, const Vec3& normal,
          float u0 = 0.0f, float v0 = 0.0f, float u1 = 1.0f, float v1 = 1.0f, float step = 0.0f);

// Jak rect, ale UV liczone z wymiarów: texPerMeter powtórzeń tekstury na metr.
void rectTiled(const Vec3& origin, const Vec3& U, const Vec3& V, const Vec3& normal,
               float texPerMeter, float uOffset = 0.0f, float vOffset = 0.0f, float step = 0.0f);

// Płaszczyzna origin + u*U + v*V (U, V - wektory jednostkowe) dla u w [u0,u1], v w [v0,v1],
// z prostokątnymi otworami. Linie siatki leżą na wspólnych wielokrotnościach kroku oraz na
// krawędziach otworów, więc sąsiadujące ściany mają identyczne wierzchołki na krawędziach
// (brak szczelin typu "T-junction"). UV = (u, v) * texPerMeter.
struct Hole { float u0, u1, v0, v1; };
void gridPlane(const Vec3& origin, const Vec3& U, const Vec3& V, const Vec3& normal,
               float u0, float u1, float v0, float v1,
               const std::vector<Hole>& holes = {},
               const std::vector<float>& extraU = {}, const std::vector<float>& extraV = {},
               float texPerMeter = 1.0f, float step = 0.0f);

enum BoxFace : unsigned {
    POS_X = 1, NEG_X = 2, POS_Y = 4, NEG_Y = 8, POS_Z = 16, NEG_Z = 32, ALL_FACES = 63
};
// Prostopadłościan [mn, mx]; faces - maska ścian do narysowania.
void box(const Vec3& mn, const Vec3& mx, float texPerMeter = 1.0f, unsigned faces = ALL_FACES,
         float step = 0.0f, bool rotateUV = false);

// Walec wzdłuż osi +Y od y=0 do y=height.
void cylinder(float radius, float height, bool capBottom = true, bool capTop = true,
              int segments = 0, float texPerMeter = 1.0f);
// Ścięty stożek (rBottom na y=0, rTop na y=height).
void frustum(float rBottom, float rTop, float height, bool capBottom = true, bool capTop = true,
             int segments = 0, float texPerMeter = 1.0f);
// Walec wzdłuż osi +X od x=x0 do x=x1 (np. zawias, uchwyt).
void cylinderX(float radius, float x0, float x1, bool caps = true, int segments = 0);

// Koło / pierścień w płaszczyźnie XZ na wysokości y (siatka biegunowa o równej gęstości).
void disc(float radius, float y, bool facingUp, int segments = 0);
void annulus(float rInner, float rOuter, float y, bool facingUp, int segments = 0);

void sphere(float radius, int stacks = 0, int slices = 0);

// Bryła obrotowa: profil (r[i], y[i]) obracany wokół osi Y. Normalne gładkie,
// powtórzony punkt w profilu daje ostrą krawędź.
void lathe(const std::vector<float>& r, const std::vector<float>& y, int segments = 0);

// Rurka wzdłuż łamanej (łodygi, druty). Promień zmienia się liniowo r0 -> r1.
void tube(const std::vector<Vec3>& path, float r0, float r1, int segments = 8,
          bool capStart = true, bool capEnd = true);

// Powierzchnia parametryczna f(s,t), s,t w [0,1]; normalne liczone numerycznie.
void parametric(int nu, int nv, const std::function<Vec3(float s, float t)>& f,
                bool flipNormals = false);

// ----------------------------------------------------------------------------
//  Napisy zbudowane z trójkątów (czcionka stb_easy_font)
//  Tekst leży w płaszczyźnie XY lokalnego układu (x w prawo, y w górę, normalna +Z).
// ----------------------------------------------------------------------------
float textWidth(const char* s, float capHeight);
void textCentered(const char* s, float capHeight, float cx, float cy);

// ----------------------------------------------------------------------------
//  Display listy: statyczną geometrię kompilujemy raz, potem tylko glCallList.
// ----------------------------------------------------------------------------
extern bool useDisplayLists;

class CachedList {
public:
    void draw(const std::function<void()>& build);
    void reset();
private:
    GLuint id = 0;
};

} // namespace geo
