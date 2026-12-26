#include "mesh.hpp"

static uint8_t u8(float v) { return (uint8_t)(sat(v) * 255.f + .5f); }

void MeshBuilder::emit(Vec3 a, Vec3 b, Vec3 c, Color k, Vec3 n) {
    float j = 1 + (rng.f() - .5f) * 2 * jitter;
    Vertex x;
    x.n[0] = (int8_t)(n.x * 127); x.n[1] = (int8_t)(n.y * 127); x.n[2] = (int8_t)(n.z * 127);
    x.n[3] = (int8_t)(sat(sway) * 127);
    x.c[0] = u8(k.r * j); x.c[1] = u8(k.g * j); x.c[2] = u8(k.b * j); x.c[3] = u8(glow);
    x.p = a; v.push_back(x); x.p = b; v.push_back(x); x.p = c; v.push_back(x);
}
void MeshBuilder::tri(Vec3 a, Vec3 b, Vec3 c) {
    Vec3 A = cur.pt(a), B = cur.pt(b), C = cur.pt(c), n = cross(B - A, C - A);
    if (dot(n, n) < 1e-14f) return;
    // Colour functions see builder-local space, so markings follow the part.
    Color k = paint ? paint((a + b + c) / 3, normalize(cross(b - a, c - a))) : col;
    if (dot(cross(cur.x, cur.y), cur.z) < 0) { std::swap(B, C); n = -n; }
    emit(A, B, C, k, normalize(n));
}
void MeshBuilder::triShade(Vec3 a, Vec3 b, Vec3 c, Vec3 d) {
    uint32_t s = rng.s; tri(a, b, c); uint32_t e = rng.s; rng.s = s; tri(a, c, d); rng.s = e; // same jitter on both halves
}

void MeshBuilder::box(Vec3 c, Vec3 s, float b) {
    Vec3 h = s * .5f; b = std::min(b, std::min(h.x, std::min(h.y, h.z)) * .95f);
    push(xfMove(c));
    auto face = [&](Vec3 u, Vec3 w, Vec3 n, float hu, float hw, float hn) {
        Vec3 o = n * hn; float iu = hu - b, iw = hw - b;
        quad(o - u * iu - w * iw, o + u * iu - w * iw, o + u * iu + w * iw, o - u * iu + w * iw);
    };
    Vec3 X{1, 0, 0}, Y{0, 1, 0}, Z{0, 0, 1};
    face(X, Y, Z, h.x, h.y, h.z); face(-X, Y, -Z, h.x, h.y, h.z);
    face(-Z, Y, X, h.z, h.y, h.x); face(Z, Y, -X, h.z, h.y, h.x);
    face(X, -Z, Y, h.x, h.z, h.y); face(X, Z, -Y, h.x, h.z, h.y);
    if (b > 0) {
        Vec3 i = h - Vec3{b, b, b};
        auto P = [&](int sx, int sy, int sz, int ax) { // corner vertex pushed out along one axis
            return Vec3{sx * (ax == 0 ? h.x : i.x), sy * (ax == 1 ? h.y : i.y), sz * (ax == 2 ? h.z : i.z)};
        };
        auto orient = [&](Vec3 a, Vec3 b2, Vec3 c2, Vec3 d) {
            Vec3 n = cross(b2 - a, c2 - a); if (dot(n, a + b2 + c2 + d) < 0) quad(a, d, c2, b2); else quad(a, b2, c2, d);
        };
        for (int a = -1; a <= 1; a += 2) for (int d = -1; d <= 1; d += 2) {
            orient(P(-1, a, d, 1), P(1, a, d, 1), P(1, a, d, 2), P(-1, a, d, 2));
            orient(P(a, -1, d, 0), P(a, 1, d, 0), P(a, 1, d, 2), P(a, -1, d, 2));
            orient(P(a, d, -1, 0), P(a, d, 1, 0), P(a, d, 1, 1), P(a, d, -1, 1));
            for (int e = -1; e <= 1; e += 2) {
                Vec3 p = P(a, d, e, 0), q = P(a, d, e, 1), r = P(a, d, e, 2);
                if (dot(cross(q - p, r - p), p + q + r) < 0) tri(p, r, q); else tri(p, q, r);
            }
        }
    }
    pop();
}

void MeshBuilder::lathe(const std::vector<Vec2>& pr, int segs, float phase) {
    auto P = [&](size_t i, int s) { float a = (s % segs) * TAU / segs + phase; return Vec3{std::sin(a) * pr[i].x, pr[i].y, std::cos(a) * pr[i].x}; };
    for (size_t i = 0; i + 1 < pr.size(); i++) for (int s = 0; s < segs; s++) {
        Vec3 a = P(i, s), b = P(i, s + 1), c = P(i + 1, s + 1), d = P(i + 1, s);
        if (pr[i].x < 1e-5f) tri(a, c, d); else if (pr[i + 1].x < 1e-5f) tri(a, b, c); else quad(a, b, c, d);
    }
}
void MeshBuilder::cyl(Vec3 base, float r0, float r1, float h, int segs, float phase) {
    push(xfMove(base)); lathe({{0, 0}, {r0, 0}, {r1, h}, {0, h}}, segs, phase); pop();
}

void MeshBuilder::icosphere(int detail, const std::function<Vec3(Vec3)>& place) {
    const float t = 1.618034f;
    static const Vec3 V[12] = {{-1, t, 0}, {1, t, 0}, {-1, -t, 0}, {1, -t, 0}, {0, -1, t}, {0, 1, t}, {0, -1, -t}, {0, 1, -t}, {t, 0, -1}, {t, 0, 1}, {-t, 0, -1}, {-t, 0, 1}};
    static const int F[20][3] = {{0, 11, 5}, {0, 5, 1}, {0, 1, 7}, {0, 7, 10}, {0, 10, 11}, {1, 5, 9}, {5, 11, 4}, {11, 10, 2}, {10, 7, 6}, {7, 1, 8},
                                 {3, 9, 4}, {3, 4, 2}, {3, 2, 6}, {3, 6, 8}, {3, 8, 9}, {4, 9, 5}, {2, 4, 11}, {6, 2, 10}, {8, 6, 7}, {9, 8, 1}};
    std::function<void(Vec3, Vec3, Vec3, int)> rec = [&](Vec3 a, Vec3 b, Vec3 d, int l) {
        if (l == 0) { tri(place(a), place(b), place(d)); return; }
        Vec3 ab = normalize(a + b), bd = normalize(b + d), da = normalize(d + a);
        rec(a, ab, da, l - 1); rec(b, bd, ab, l - 1); rec(d, da, bd, l - 1); rec(ab, bd, da, l - 1);
    };
    for (auto& f : F) rec(normalize(V[f[0]]), normalize(V[f[1]]), normalize(V[f[2]]), detail);
}
void MeshBuilder::ball(Vec3 c, Vec3 r, int detail, float lump) {
    float seed = rng.range(0, 90);
    icosphere(detail, [&](Vec3 n) { float k = 1 + (lump > 0 ? (noise3(n * 2.1f + Vec3{seed, seed * .7f, seed * .3f}) - .5f) * 2 * lump : 0); return c + n * r * k; });
}
void MeshBuilder::sculpt(int detail, const std::function<Vec3(Vec3)>& shape) { icosphere(detail, shape); }
void MeshBuilder::disc(Vec3 c, float rx, float ry, float depth, int segs, float rot) {
    std::vector<Vec2> p; for (int i = 0; i < segs; i++) { float a = i * TAU / segs, u = std::cos(a) * rx, w = std::sin(a) * ry; p.push_back({u * std::cos(rot) - w * std::sin(rot), u * std::sin(rot) + w * std::cos(rot)}); }
    push(xfMove(c)); extrude(p, depth); pop();
}

void MeshBuilder::loft(const std::vector<Ring>& R, int segs, bool capA, bool capB, float phase) {
    size_t n = R.size();
    std::vector<Vec3> pts(n * segs);
    for (size_t i = 0; i < n; i++) {
        Vec3 d = normalize(R[std::min(i + 1, n - 1)].c - R[i ? i - 1 : 0].c); // frame follows the spine
        Vec3 ref = std::fabs(d.z) > .9f ? Vec3{0, 1, 0} : Vec3{0, 0, 1};
        Vec3 x = normalize(cross(d, ref)); if (std::fabs(d.z) > .9f) x = normalize(cross(ref, d));
        Vec3 z = cross(x, d);
        for (int s = 0; s < segs; s++) { float a = s * TAU / segs + phase; pts[i * segs + s] = R[i].c + x * (std::sin(a) * R[i].rx) + z * (std::cos(a) * R[i].rz); }
    }
    // Winding depends on the spine direction; test it once against the first facet.
    auto P = [&](size_t i, int s) { return pts[i * segs + s % segs]; };
    bool flip = false;
    for (size_t i = 0; i + 1 < n; i++) if (R[i].rx > 1e-4f && R[i + 1].rx > 1e-4f) {
        Vec3 a = P(i, 0), b = P(i, 1), c2 = P(i + 1, 1); flip = dot(cross(b - a, c2 - a), (a + b + c2) / 3 - (R[i].c + R[i + 1].c) * .5f) < 0; break;
    }
    auto Q = [&](Vec3 a, Vec3 b, Vec3 c2, Vec3 d) { if (flip) quad(a, d, c2, b); else quad(a, b, c2, d); };
    auto T = [&](Vec3 a, Vec3 b, Vec3 c2) { if (flip) tri(a, c2, b); else tri(a, b, c2); };
    for (size_t i = 0; i + 1 < n; i++) for (int s = 0; s < segs; s++) Q(P(i, s), P(i, s + 1), P(i + 1, s + 1), P(i + 1, s));
    for (int s = 0; s < segs; s++) {
        if (capA) T(R[0].c, P(0, s + 1), P(0, s));
        if (capB) T(R[n - 1].c, P(n - 1, s), P(n - 1, s + 1));
    }
}
void MeshBuilder::tube(const std::vector<Vec3>& p, float r0, float r1, int segs) {
    std::vector<Ring> r; for (size_t i = 0; i < p.size(); i++) { float k = lerp(r0, r1, p.size() > 1 ? i / float(p.size() - 1) : 0); r.push_back({p[i], k, k}); }
    loft(r, segs);
}
void MeshBuilder::crystal(Vec3 b, float r, float h, int segs) {
    push(xfMove(b)); lathe({{0, 0}, {r * .72f, h * .12f}, {r, h * .42f}, {r * .74f, h * .74f}, {0, h}}, segs); pop();
}
void MeshBuilder::extrude(const std::vector<Vec2>& poly, float d) {
    Vec2 c{}; for (auto p : poly) c = c + p; c = c * (1.f / poly.size());
    float area = 0; for (size_t i = 0; i < poly.size(); i++) { Vec2 a = poly[i], b = poly[(i + 1) % poly.size()]; area += a.x * b.y - b.x * a.y; }
    float h = d / 2;
    for (size_t i = 0; i < poly.size(); i++) {
        Vec2 a = poly[i], b = poly[(i + 1) % poly.size()]; if (area < 0) std::swap(a, b);
        tri({c.x, c.y, h}, {a.x, a.y, h}, {b.x, b.y, h}); tri({c.x, c.y, -h}, {b.x, b.y, -h}, {a.x, a.y, -h});
        quad({a.x, a.y, -h}, {b.x, b.y, -h}, {b.x, b.y, h}, {a.x, a.y, h});
    }
}
void MeshBuilder::paw(float s, float d) {
    auto disc = [&](float x, float y, float rx, float ry, float rot) {
        std::vector<Vec2> p; for (int i = 0; i < 9; i++) { float a = i * TAU / 9, u = std::cos(a) * rx, w = std::sin(a) * ry; p.push_back({(x + u * std::cos(rot) - w * std::sin(rot)) * s, (y + u * std::sin(rot) + w * std::cos(rot)) * s}); }
        extrude(p, d);
    };
    disc(0, -.2f, .34f, .27f, 0); disc(-.4f, .16f, .13f, .18f, .5f); disc(-.15f, .38f, .13f, .19f, .15f); disc(.15f, .38f, .13f, .19f, -.15f); disc(.4f, .16f, .13f, .18f, -.5f);
}
void MeshBuilder::append(const MeshBuilder& o) {
    for (Vertex x : o.v) {
        x.p = cur.pt(x.p); Vec3 n = normalize(cur.dir({x.n[0] / 127.f, x.n[1] / 127.f, x.n[2] / 127.f}));
        x.n[0] = (int8_t)(n.x * 127); x.n[1] = (int8_t)(n.y * 127); x.n[2] = (int8_t)(n.z * 127); v.push_back(x);
    }
}
