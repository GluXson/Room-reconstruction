#include "Geometry.h"
#include <algorithm>

// stb_easy_font to czcionka zbudowana z prostokątów - zamieniamy je na trójkąty
#include "stb_easy_font.h"

namespace geo {

float gridStep = 0.05f;
long long triangleCount = 0;
bool useDisplayLists = true;

// ----------------------------------------------------------------------------
//  Gęstość
// ----------------------------------------------------------------------------
int divisions(float length, float step, int minDiv) {
    float s = step > 0.0f ? step : gridStep;
    int n = (int)std::ceil(length / s - 1e-4f);
    return std::max(minDiv, n);
}

int segmentsForRadius(float radius, int minSeg, int maxSeg) {
    int n = (int)std::ceil(2.0f * PI * radius / gridStep);
    n = std::max(minSeg, std::min(maxSeg, n));
    return (n + 3) / 4 * 4;   // wielokrotność 4 - symetryczne bryły
}

// ----------------------------------------------------------------------------
//  Materiały
// ----------------------------------------------------------------------------
Material material(float r, float g, float b, float specular, float shininess, float ambientFactor) {
    Material m{};
    m.ambient[0] = r * ambientFactor; m.ambient[1] = g * ambientFactor; m.ambient[2] = b * ambientFactor; m.ambient[3] = 1.0f;
    m.diffuse[0] = r; m.diffuse[1] = g; m.diffuse[2] = b; m.diffuse[3] = 1.0f;
    m.specular[0] = m.specular[1] = m.specular[2] = specular; m.specular[3] = 1.0f;
    m.emission[0] = m.emission[1] = m.emission[2] = 0.0f; m.emission[3] = 1.0f;
    m.shininess = shininess;
    return m;
}

Material withEmission(Material m, float r, float g, float b) {
    m.emission[0] = r; m.emission[1] = g; m.emission[2] = b;
    return m;
}

Material withAlpha(Material m, float alpha) {
    m.ambient[3] = m.diffuse[3] = m.specular[3] = m.emission[3] = alpha;
    return m;
}

static void applyMaterial(GLenum face, const Material& m) {
    glMaterialfv(face, GL_AMBIENT, m.ambient);
    glMaterialfv(face, GL_DIFFUSE, m.diffuse);
    glMaterialfv(face, GL_SPECULAR, m.specular);
    glMaterialfv(face, GL_EMISSION, m.emission);
    glMaterialf(face, GL_SHININESS, std::max(0.0f, std::min(128.0f, m.shininess)));
}

void setMaterial(const Material& m) { applyMaterial(GL_FRONT_AND_BACK, m); }

void setMaterial(const Material& front, const Material& back) {
    applyMaterial(GL_FRONT, front);
    applyMaterial(GL_BACK, back);
}

// ----------------------------------------------------------------------------
//  Trójkąty
// ----------------------------------------------------------------------------
void begin() { glBegin(GL_TRIANGLES); }
void end() { glEnd(); }

static inline void emit(const Vertex& v) {
    glNormal3f(v.n.x, v.n.y, v.n.z);
    glTexCoord2f(v.u, v.v);
    glVertex3f(v.p.x, v.p.y, v.p.z);
}

void triangle(const Vertex& a, const Vertex& b, const Vertex& c) {
    Vec3 fn = cross(b.p - a.p, c.p - a.p);
    if (dot(fn, fn) < 1e-24f) return;                 // trójkąt zdegenerowany - pomijamy
    Vec3 ref = a.n + b.n + c.n;
    ++triangleCount;
    emit(a);
    if (dot(fn, ref) >= 0.0f) { emit(b); emit(c); }  // już CCW względem normalnej
    else { emit(c); emit(b); }                       // odwracamy kolejność
}

// ----------------------------------------------------------------------------
//  Prostokąty i prostopadłościany
// ----------------------------------------------------------------------------
void rect(const Vec3& origin, const Vec3& U, const Vec3& V, const Vec3& normal,
          float u0, float v0, float u1, float v1, float step) {
    const int nu = divisions(length(U), step);
    const int nv = divisions(length(V), step);
    const Vec3 n = normalize(normal);

    auto make = [&](int i, int j) {
        float s = (float)i / nu, t = (float)j / nv;
        Vertex v;
        v.p = origin + U * s + V * t;
        v.n = n;
        v.u = u0 + (u1 - u0) * s;
        v.v = v0 + (v1 - v0) * t;
        return v;
    };

    begin();
    for (int j = 0; j < nv; ++j) {
        for (int i = 0; i < nu; ++i) {
            Vertex A = make(i, j), B = make(i + 1, j), C = make(i + 1, j + 1), D = make(i, j + 1);
            // naprzemienne przekątne - symetryczne cieniowanie
            if ((i + j) & 1) { triangle(A, B, C); triangle(A, C, D); }
            else { triangle(A, B, D); triangle(B, C, D); }
        }
    }
    end();
}

void rectTiled(const Vec3& origin, const Vec3& U, const Vec3& V, const Vec3& normal,
               float texPerMeter, float uOffset, float vOffset, float step) {
    rect(origin, U, V, normal, uOffset, vOffset,
         uOffset + length(U) * texPerMeter, vOffset + length(V) * texPerMeter, step);
}

static std::vector<float> breakpoints(float a, float b, float step,
                                      const std::vector<float>& extra, const std::vector<Hole>& holes, bool alongU) {
    std::vector<float> p = { a, b };
    for (int k = (int)std::ceil(a / step); (float)k * step < b; ++k) p.push_back((float)k * step);
    for (float e : extra) p.push_back(e);
    for (const Hole& h : holes) {
        p.push_back(alongU ? h.u0 : h.v0);
        p.push_back(alongU ? h.u1 : h.v1);
    }
    std::vector<float> out;
    std::sort(p.begin(), p.end());
    for (float x : p) {
        if (x < a - 1e-5f || x > b + 1e-5f) continue;
        if (out.empty() || x - out.back() > 1e-4f) out.push_back(std::max(a, std::min(b, x)));
    }
    return out;
}

void gridPlane(const Vec3& origin, const Vec3& U, const Vec3& V, const Vec3& normal,
               float u0, float u1, float v0, float v1, const std::vector<Hole>& holes,
               const std::vector<float>& extraU, const std::vector<float>& extraV,
               float tpm, float step) {
    const float s = step > 0.0f ? step : gridStep;
    const std::vector<float> us = breakpoints(u0, u1, s, extraU, holes, true);
    const std::vector<float> vs = breakpoints(v0, v1, s, extraV, holes, false);
    const Vec3 n = normalize(normal);

    auto make = [&](float u, float v) {
        Vertex vx;
        vx.p = origin + U * u + V * v;
        vx.n = n;
        vx.u = u * tpm;
        vx.v = v * tpm;
        return vx;
    };

    begin();
    for (size_t j = 0; j + 1 < vs.size(); ++j) {
        for (size_t i = 0; i + 1 < us.size(); ++i) {
            float cu = 0.5f * (us[i] + us[i + 1]), cv = 0.5f * (vs[j] + vs[j + 1]);
            bool inHole = false;
            for (const Hole& h : holes)
                if (cu > h.u0 && cu < h.u1 && cv > h.v0 && cv < h.v1) { inHole = true; break; }
            if (inHole) continue;
            Vertex A = make(us[i], vs[j]), B = make(us[i + 1], vs[j]);
            Vertex C = make(us[i + 1], vs[j + 1]), D = make(us[i], vs[j + 1]);
            if ((i + j) & 1) { triangle(A, B, C); triangle(A, C, D); }
            else { triangle(A, B, D); triangle(B, C, D); }
        }
    }
    end();
}

void box(const Vec3& mn, const Vec3& mx, float tpm, unsigned faces, float step, bool rotateUV) {
    const Vec3 d = mx - mn;
    auto face = [&](const Vec3& o, const Vec3& U, const Vec3& V, const Vec3& n, float uo, float vo) {
        if (rotateUV) rectTiled(o, V, U, n, tpm, vo * tpm, uo * tpm, step);
        else          rectTiled(o, U, V, n, tpm, uo * tpm, vo * tpm, step);
    };
    if (faces & POS_X) face({ mx.x, mn.y, mn.z }, { 0, 0, d.z }, { 0, d.y, 0 }, { 1, 0, 0 }, mn.z, mn.y);
    if (faces & NEG_X) face({ mn.x, mn.y, mn.z }, { 0, 0, d.z }, { 0, d.y, 0 }, { -1, 0, 0 }, mn.z, mn.y);
    if (faces & POS_Y) face({ mn.x, mx.y, mn.z }, { d.x, 0, 0 }, { 0, 0, d.z }, { 0, 1, 0 }, mn.x, mn.z);
    if (faces & NEG_Y) face({ mn.x, mn.y, mn.z }, { d.x, 0, 0 }, { 0, 0, d.z }, { 0, -1, 0 }, mn.x, mn.z);
    if (faces & POS_Z) face({ mn.x, mn.y, mx.z }, { d.x, 0, 0 }, { 0, d.y, 0 }, { 0, 0, 1 }, mn.x, mn.y);
    if (faces & NEG_Z) face({ mn.x, mn.y, mn.z }, { d.x, 0, 0 }, { 0, d.y, 0 }, { 0, 0, -1 }, mn.x, mn.y);
}

// ----------------------------------------------------------------------------
//  Bryły obrotowe
// ----------------------------------------------------------------------------
void annulus(float rIn, float rOut, float y, bool facingUp, int seg) {
    if (seg <= 0) seg = segmentsForRadius(rOut);
    const int rings = divisions(rOut - rIn);
    const Vec3 n(0.0f, facingUp ? 1.0f : -1.0f, 0.0f);
    const float inv = 0.5f / rOut;

    auto make = [&](float r, float a) {
        Vertex v;
        v.p = Vec3(r * std::cos(a), y, r * std::sin(a));
        v.n = n;
        v.u = 0.5f + v.p.x * inv;
        v.v = 0.5f + v.p.z * inv;
        return v;
    };

    begin();
    for (int k = 0; k < rings; ++k) {
        float ra = rIn + (rOut - rIn) * k / rings;
        float rb = rIn + (rOut - rIn) * (k + 1) / rings;
        for (int i = 0; i < seg; ++i) {
            float a0 = 2.0f * PI * i / seg, a1 = 2.0f * PI * (i + 1) / seg;
            Vertex A = make(ra, a0), B = make(rb, a0), C = make(rb, a1), D = make(ra, a1);
            triangle(A, B, C);
            triangle(A, C, D);   // przy r=0 zdegenerowany - zostanie pominięty
        }
    }
    end();
}

void disc(float radius, float y, bool facingUp, int seg) { annulus(0.0f, radius, y, facingUp, seg); }

void frustum(float r0, float r1, float h, bool capB, bool capT, int seg, float tpm) {
    if (seg <= 0) seg = segmentsForRadius(std::max(r0, r1));
    const float slant = std::sqrt((r1 - r0) * (r1 - r0) + h * h);
    const int rings = divisions(slant);
    const float circ = 2.0f * PI * std::max(r0, r1);

    auto make = [&](int i, int j) {
        float a = 2.0f * PI * i / seg;
        float t = (float)j / rings;
        float r = r0 + (r1 - r0) * t;
        Vertex v;
        v.p = Vec3(r * std::cos(a), h * t, r * std::sin(a));
        v.n = normalize(Vec3(h * std::cos(a), r0 - r1, h * std::sin(a)));
        v.u = (float)i / seg * circ * tpm;
        v.v = slant * t * tpm;
        return v;
    };

    begin();
    for (int j = 0; j < rings; ++j)
        for (int i = 0; i < seg; ++i) {
            Vertex A = make(i, j), B = make(i + 1, j), C = make(i + 1, j + 1), D = make(i, j + 1);
            triangle(A, B, C);
            triangle(A, C, D);
        }
    end();

    if (capB && r0 > 0.0f) disc(r0, 0.0f, false, seg);
    if (capT && r1 > 0.0f) disc(r1, h, true, seg);
}

void cylinder(float radius, float height, bool capB, bool capT, int seg, float tpm) {
    frustum(radius, radius, height, capB, capT, seg, tpm);
}

void cylinderX(float radius, float x0, float x1, bool caps, int seg) {
    glPushMatrix();
    glTranslatef(x0, 0.0f, 0.0f);
    glRotatef(-90.0f, 0.0f, 0.0f, 1.0f);       // oś +Y -> oś +X
    cylinder(radius, x1 - x0, caps, caps, seg);
    glPopMatrix();
}

void sphere(float radius, int stacks, int slices) {
    if (slices <= 0) slices = segmentsForRadius(radius, 24, 96);
    if (stacks <= 0) stacks = std::max(12, slices / 2);

    auto make = [&](int i, int j) {
        float phi = PI * i / stacks;
        float th = 2.0f * PI * j / slices;
        Vertex v;
        v.n = Vec3(std::sin(phi) * std::cos(th), std::cos(phi), std::sin(phi) * std::sin(th));
        v.p = v.n * radius;
        v.u = (float)j / slices;
        v.v = 1.0f - (float)i / stacks;
        return v;
    };

    begin();
    for (int i = 0; i < stacks; ++i)
        for (int j = 0; j < slices; ++j) {
            Vertex A = make(i, j), B = make(i + 1, j), C = make(i + 1, j + 1), D = make(i, j + 1);
            triangle(A, B, C);
            triangle(A, C, D);
        }
    end();
}

void lathe(const std::vector<float>& r, const std::vector<float>& y, int seg) {
    const size_t n = std::min(r.size(), y.size());
    if (n < 2) return;
    if (seg <= 0) seg = segmentsForRadius(*std::max_element(r.begin(), r.end()));

    // normalne odcinków profilu (w płaszczyźnie r-y)
    std::vector<float> snr(n - 1, 0.0f), sny(n - 1, 0.0f);
    std::vector<bool> valid(n - 1, false);
    for (size_t i = 0; i + 1 < n; ++i) {
        float dr = r[i + 1] - r[i], dy = y[i + 1] - y[i];
        float len = std::sqrt(dr * dr + dy * dy);
        if (len > 1e-6f) { snr[i] = dy / len; sny[i] = -dr / len; valid[i] = true; }
    }
    // normalne w punktach profilu = średnia sąsiednich odcinków
    std::vector<float> vnr(n, 0.0f), vny(n, 0.0f);
    for (size_t i = 0; i < n; ++i) {
        float ar = 0.0f, ay = 0.0f;
        if (i > 0 && valid[i - 1]) { ar += snr[i - 1]; ay += sny[i - 1]; }
        if (i + 1 < n && valid[i]) { ar += snr[i]; ay += sny[i]; }
        float l = std::sqrt(ar * ar + ay * ay);
        if (l > 1e-6f) { vnr[i] = ar / l; vny[i] = ay / l; }
    }

    begin();
    for (size_t i = 0; i + 1 < n; ++i) {
        if (!valid[i]) continue;
        // dla odcinka ze zdublowanym końcem używamy normalnej samego odcinka (ostra krawędź)
        float nr0 = vnr[i], ny0 = vny[i], nr1 = vnr[i + 1], ny1 = vny[i + 1];
        if (i > 0 && !valid[i - 1]) { nr0 = snr[i]; ny0 = sny[i]; }
        if (i + 2 < n && !valid[i + 1]) { nr1 = snr[i]; ny1 = sny[i]; }

        float dr = r[i + 1] - r[i], dy = y[i + 1] - y[i];
        int sub = divisions(std::sqrt(dr * dr + dy * dy));
        for (int k = 0; k < sub; ++k) {
            float t0 = (float)k / sub, t1 = (float)(k + 1) / sub;
            auto make = [&](float t, int j) {
                float a = 2.0f * PI * j / seg;
                float rr = r[i] + dr * t, yy = y[i] + dy * t;
                float nr = nr0 + (nr1 - nr0) * t, ny = ny0 + (ny1 - ny0) * t;
                Vertex v;
                v.p = Vec3(rr * std::cos(a), yy, rr * std::sin(a));
                v.n = normalize(Vec3(nr * std::cos(a), ny, nr * std::sin(a)));
                v.u = (float)j / seg;
                v.v = yy;
                return v;
            };
            for (int j = 0; j < seg; ++j) {
                Vertex A = make(t0, j), B = make(t1, j), C = make(t1, j + 1), D = make(t0, j + 1);
                triangle(A, B, C);
                triangle(A, C, D);
            }
        }
    }
    end();
}

void tube(const std::vector<Vec3>& path, float r0, float r1, int seg, bool capStart, bool capEnd) {
    const size_t n = path.size();
    if (n < 2) return;

    std::vector<float> dist(n, 0.0f);
    for (size_t i = 1; i < n; ++i) dist[i] = dist[i - 1] + length(path[i] - path[i - 1]);
    const float total = std::max(dist[n - 1], 1e-6f);

    // styczne i ramki "transportu równoległego" (brak skręcania rurki)
    std::vector<Vec3> T(n), N(n), B(n);
    for (size_t i = 0; i < n; ++i) {
        size_t a = i > 0 ? i - 1 : 0, b = i + 1 < n ? i + 1 : n - 1;
        T[i] = normalize(path[b] - path[a]);
    }
    Vec3 ref = std::fabs(T[0].y) < 0.9f ? Vec3(0, 1, 0) : Vec3(1, 0, 0);
    N[0] = normalize(cross(T[0], ref));
    B[0] = cross(T[0], N[0]);
    for (size_t i = 1; i < n; ++i) {
        N[i] = normalize(N[i - 1] - T[i] * dot(N[i - 1], T[i]));
        B[i] = cross(T[i], N[i]);
    }

    auto make = [&](size_t i, int j) {
        float a = 2.0f * PI * j / seg;
        float r = r0 + (r1 - r0) * (dist[i] / total);
        Vec3 dir = N[i] * std::cos(a) + B[i] * std::sin(a);
        Vertex v;
        v.p = path[i] + dir * r;
        v.n = dir;
        v.u = (float)j / seg;
        v.v = dist[i];
        return v;
    };

    begin();
    for (size_t i = 0; i + 1 < n; ++i)
        for (int j = 0; j < seg; ++j) {
            Vertex A = make(i, j), Bv = make(i + 1, j), C = make(i + 1, j + 1), D = make(i, j + 1);
            triangle(A, Bv, C);
            triangle(A, C, D);
        }
    // zaślepki końców
    auto cap = [&](size_t i, const Vec3& normal) {
        Vertex c; c.p = path[i]; c.n = normal;
        for (int j = 0; j < seg; ++j) {
            Vertex a = make(i, j), b = make(i, j + 1);
            a.n = normal; b.n = normal;
            triangle(c, a, b);
        }
    };
    if (capStart) cap(0, -T[0]);
    if (capEnd) cap(n - 1, T[n - 1]);
    end();
}

void parametric(int nu, int nv, const std::function<Vec3(float, float)>& f, bool flip) {
    nu = std::max(1, nu);
    nv = std::max(1, nv);
    const float e = 1e-3f;
    auto clampf = [](float x, float lo, float hi) { return std::max(lo, std::min(hi, x)); };

    auto make = [&](int i, int j) {
        float s = (float)i / nu, t = (float)j / nv;
        // normalna z różnic skończonych (z odsunięciem od krawędzi - działa też na czubku liścia)
        float sc = clampf(s, 2 * e, 1 - 2 * e), tc = clampf(t, 2 * e, 1 - 2 * e);
        Vec3 du = f(sc + e, tc) - f(sc - e, tc);
        Vec3 dv = f(sc, tc + e) - f(sc, tc - e);
        Vec3 n = normalize(cross(du, dv));
        Vertex v;
        v.p = f(s, t);
        v.n = flip ? -n : n;
        v.u = s;
        v.v = t;
        return v;
    };

    begin();
    for (int j = 0; j < nv; ++j)
        for (int i = 0; i < nu; ++i) {
            Vertex A = make(i, j), B = make(i + 1, j), C = make(i + 1, j + 1), D = make(i, j + 1);
            triangle(A, B, C);
            triangle(A, C, D);
        }
    end();
}

// ----------------------------------------------------------------------------
//  Tekst
// ----------------------------------------------------------------------------
static const float kFontCapUnits = 7.0f;   // wysokość wielkiej litery w jednostkach stb_easy_font

float textWidth(const char* s, float capHeight) {
    return stb_easy_font_width(const_cast<char*>(s)) * capHeight / kFontCapUnits;
}

void textCentered(const char* s, float capHeight, float cx, float cy) {
    static std::vector<char> buffer(64 * 1024);
    const float scale = capHeight / kFontCapUnits;
    int quads = stb_easy_font_print(0.0f, 0.0f, const_cast<char*>(s), nullptr,
                                    buffer.data(), (int)buffer.size());
    // szerokość bez odstępu za ostatnim znakiem
    float minX = 1e9f, maxX = -1e9f;
    const float* f = reinterpret_cast<const float*>(buffer.data());
    for (int q = 0; q < quads * 4; ++q) {
        float x = f[q * 4 + 0];
        minX = std::min(minX, x);
        maxX = std::max(maxX, x);
    }
    if (quads == 0) return;
    const float x0 = cx - (minX + maxX) * 0.5f * scale;
    const float yTop = cy + capHeight * 0.5f;

    begin();
    for (int q = 0; q < quads; ++q) {
        Vertex v[4];
        for (int k = 0; k < 4; ++k) {
            const float* p = f + (q * 4 + k) * 4;   // x, y, z, kolor (4 bajty = 1 float)
            v[k].p = Vec3(x0 + p[0] * scale, yTop - p[1] * scale, 0.0f);
            v[k].n = Vec3(0.0f, 0.0f, 1.0f);
        }
        triangle(v[0], v[1], v[2]);
        triangle(v[0], v[2], v[3]);
    }
    end();
}

// ----------------------------------------------------------------------------
//  Display listy
// ----------------------------------------------------------------------------
void CachedList::draw(const std::function<void()>& build) {
    if (!useDisplayLists) { build(); return; }
    if (id == 0) {
        id = glGenLists(1);
        if (id == 0) { build(); return; }
        glNewList(id, GL_COMPILE);
        build();
        glEndList();
    }
    glCallList(id);
}

void CachedList::reset() {
    if (id != 0) glDeleteLists(id, 1);
    id = 0;
}

} // namespace geo
