#include "world.hpp"

static float riverZ(float x) { return -21 + 5 * std::sin(x * .055f + .4f) + 1.6f * std::sin(x * .13f); }
float World::river(float x, float z) const {
    if (kind == ARENA) return 1000;
    float s = 5 * .055f * std::cos(x * .055f + .4f) + 1.6f * .13f * std::cos(x * .13f);
    return std::fabs(z - riverZ(x)) / std::sqrt(1 + s * s);
}
static float segDist(Vec2 p, Vec2 a, Vec2 b) { Vec2 d = b - a, q = p - a; float t = sat((q.x * d.x + q.y * d.y) / std::max(1e-5f, d.x * d.x + d.y * d.y)); return length(q - d * t); }
float World::path(float x, float z) const { float best = -99; for (auto& s : segs) best = std::max(best, s.w - segDist({x, z}, s.a, s.b)); return best; }
float World::plaza(float x, float z) const {
    if (kind == ARENA) return 7.5f - std::sqrt(x * x + z * z);
    float a = 9.5f - std::sqrt(x * x + z * z), b = 8.f - std::sqrt(x * x + (z - 50) * (z - 50)); return std::max(a, b);
}

struct Hill { float x, z, r, h; };
static const Hill HILLS[] = {{27, 27, 17, 5.2f}, {-31, 24, 16, 4.4f}, {36, -4, 13, 3.2f}, {-40, 2, 14, 3.8f}, {24, -42, 15, 3.8f}, {-22, -44, 16, 4.6f}, {48, 34, 12, 4.f}, {-50, -26, 12, 3.4f}};
float World::terrain(float x, float z) const {
    float r = std::sqrt(x * x + z * z);
    if (kind == ARENA) return r > radius ? NO_GROUND : .35f * noise2(x * .3f + 40, z * .3f + 7) * smooth(5, 12, r) - .5f * smooth(radius - 2, radius, r);
    float h = (noise2(x * .06f + 31, z * .06f + 12) - .4f) * 1.5f;
    for (auto& k : HILLS) { float d = std::sqrt((x - k.x) * (x - k.x) + (z - k.z) * (z - k.z)) / k.r; if (d < 1) { float t = 1 - d * d; h += k.h * t * t; } }
    float calm = std::max(smooth(-6.5f, -1.f, path(x, z)) * .75f, smooth(-6, 0, plaza(x, z))); h = lerp(h, .12f, calm);   // paths and plazas are gentle
    h = lerp(h, -1.25f, 1 - smooth(1.6f, 5.6f, river(x, z)));                                                              // river bed
    float castle = smooth(40, 48, z) * (1 - smooth(24, 34, std::fabs(x))); h = lerp(h, .15f, castle);
    if (r > 60) { float o = r - 60; h += smooth(0, 14, o) * 2.5f + o * o * .0045f + noise2(x * .08f, z * .08f) * smooth(0, 20, o) * 5; }
    return h;
}
Vec3 World::slope(float x, float z) const { const float e = .4f; return {(terrain(x - e, z) - terrain(x + e, z)) / (2 * e), 0, (terrain(x, z - e) - terrain(x, z + e)) / (2 * e)}; }
bool World::inWater(Vec3 p) const { return kind == KINGDOM && p.y < WATER - .1f && river(p.x, p.z) < 5; }

float World::ground(Vec3 p, float step) const {
    float g = terrain(p.x, p.z);
    for (auto& b : bridges) {
        Vec3 d = p - b.c; float s = std::sin(b.yaw), c = std::cos(b.yaw), u = d.x * s + d.z * c, w = d.x * c - d.z * s;
        if (std::fabs(u) < b.halfLen && std::fabs(w) < b.halfW) { float k = u / b.halfLen, y = b.c.y + b.arch * (1 - k * k); if (p.y + step + .35f >= y) g = std::max(g, y); }
    }
    for (int i : grid[cell(p.z) * GN + cell(p.x)]) {
        const Collider& k = colliders[i]; if (!k.walk || p.y + step < k.y1) continue; Vec3 d = p - k.c;
        if (k.r > 0 ? lengthXZ(d) < k.r + .15f : (std::fabs(d.x * std::cos(k.yaw) - d.z * std::sin(k.yaw)) < k.hx + .15f && std::fabs(d.x * std::sin(k.yaw) + d.z * std::cos(k.yaw)) < k.hz + .15f)) g = std::max(g, k.y1);
    }
    return g;
}
void World::collide(Vec3& p, float r) const {
    for (int i : grid[cell(p.z) * GN + cell(p.x)]) {
        const Collider& k = colliders[i]; if (p.y > k.y1 - (k.walk ? .5f : 0) || p.y + 1.2f < k.y0) continue;
        Vec3 d = flat(p - k.c);
        if (k.r > 0) { float l = lengthXZ(d), m = k.r + r; if (l < m) { if (l < 1e-3f) d = {1, 0, 0}, l = 1; p.x = k.c.x + d.x / l * m; p.z = k.c.z + d.z / l * m; } }
        else {
            float cs = std::cos(k.yaw), sn = std::sin(k.yaw), lx = d.x * cs - d.z * sn, lz = d.x * sn + d.z * cs, ex = k.hx + r, ez = k.hz + r;
            if (std::fabs(lx) < ex && std::fabs(lz) < ez) { if (ex - std::fabs(lx) < ez - std::fabs(lz)) lx = lx < 0 ? -ex : ex; else lz = lz < 0 ? -ez : ez; p.x = k.c.x + lx * cs + lz * sn; p.z = k.c.z - lx * sn + lz * cs; }
        }
    }
    if (kind == KINGDOM) { float l = lengthXZ(p); if (l > radius - r) { p.x *= (radius - r) / l; p.z *= (radius - r) / l; } }
}
Vec3 World::randomSpot(Rng& r, Vec3 a, float mn, float mx) const {
    Vec3 p;
    for (int i = 0; i < 24; i++) {
        float t = r.range(0, TAU), d = r.range(mn, mx); p = {a.x + std::sin(t) * d, 0, a.z + std::cos(t) * d};
        if (lengthXZ(p) > radius - 2.5f || (kind == KINGDOM && river(p.x, p.z) < 4.5f)) continue;
        p.y = terrain(p.x, p.z); Vec3 q = p; collide(q, 1.f); if (distXZ(p, q) < .01f) return p;
    }
    float l = lengthXZ(p); if (l > radius - 3) p = p * ((radius - 3) / l); p.y = terrain(p.x, p.z); return p;
}

std::vector<uint8_t> World::groundMasks(int n, float half) const {
    std::vector<uint8_t> o(n * n * 4); auto enc = [](float d, float s) { return (uint8_t)(sat(.5f + d * s) * 255); };
    for (int j = 0; j < n; j++) for (int i = 0; i < n; i++) {
        float x = ((i + .5f) / n * 2 - 1) * half, z = ((j + .5f) / n * 2 - 1) * half; uint8_t* p = &o[(j * n + i) * 4];
        p[0] = enc(path(x, z), .22f); p[1] = enc(plaza(x, z), .22f); p[2] = kind == KINGDOM ? enc(3.9f - river(x, z), .13f) : 0; p[3] = 255;
    }
    return o;
}

void World::addPath(const std::vector<Vec2>& p, float w) {
    Vec2 last = p[0]; int n = (int)p.size();
    for (int i = 0; i + 1 < n; i++) for (int k = 1; k <= 6; k++) {
        float t = k / 6.f; Vec2 a = p[std::max(0, i - 1)], b = p[i], c = p[i + 1], d = p[std::min(n - 1, i + 2)];
        Vec2 q = (b * 2 + (c - a) * t + (a * 2 - b * 5 + c * 4 - d) * (t * t) + (b * 3 - a - c * 3 + d) * (t * t * t)) * .5f; segs.push_back({last, q, w}); last = q;
    }
}
void World::solid(Vec3 c, float r, float h, bool walk) { Collider k; k.c = c; k.r = r; k.y0 = c.y - 2; k.y1 = c.y + h; k.walk = walk; colliders.push_back(k); }
void World::solidBox(Vec3 c, float hx, float hz, float yaw, float h, bool walk) { Collider k; k.c = c; k.hx = hx; k.hz = hz; k.yaw = yaw; k.y0 = c.y - 2; k.y1 = c.y + h; k.walk = walk; colliders.push_back(k); }
void World::index() {
    grid.assign(GN * GN, {});
    for (size_t i = 0; i < colliders.size(); i++) {
        auto& k = colliders[i]; float e = (k.r > 0 ? k.r : std::sqrt(k.hx * k.hx + k.hz * k.hz)) + 2.2f;
        for (int z = cell(k.c.z - e); z <= cell(k.c.z + e); z++) for (int x = cell(k.c.x - e); x <= cell(k.c.x + e); x++) grid[z * GN + x].push_back((int)i);
    }
}

void World::build(Kind k) {
    kind = k; props.clear(); colliders.clear(); bridges.clear(); cushions.clear(); chestSpots.clear(); segs.clear(); grid.assign(GN * GN, {});
    if (k == KINGDOM) buildKingdom(); else buildArena(); index();
}

void World::buildKingdom() {
    radius = 61; Rng r(42);
    float b0 = riverZ(0), b1 = riverZ(-34);
    addPath({{0, -62}, {5, -46}, {1, b0 - 9}, {0, b0 - 4}, {0, b0 + 4}, {1, b0 + 8}, {0, 0}}, 2.7f);
    addPath({{0, 0}, {-3, 12}, {3, 26}, {1, 40}, {0, 54}}, 2.7f);
    addPath({{0, 0}, {14, 2}, {26, 10}, {44, 14}, {56, 6}}, 1.9f);
    addPath({{0, 0}, {-14, 3}, {-26, 2}, {-33, b1 + 10}, {-34, b1 + 4}, {-34, b1 - 4}, {-32, -40}, {-18, -54}, {0, -58}}, 1.9f);
    auto at = [&](float x, float z) { return Vec3{x, terrain(x, z), z}; };
    auto put = [&](PropType t, Vec3 p, float yaw = 0, float s = 1, int v = 0) { props.push_back({t, p, yaw, s, v}); };

    for (auto [x, z] : {std::pair{0.f, b0}, std::pair{-34.f, b1}}) { Bridge b{{x, .05f, z}, 0, 6.6f, 2.5f, 1.45f}; bridges.push_back(b); put(PropType::BRIDGE, b.c); }
    put(PropType::STATUE, at(0, 0)); solid(at(0, 0), 2.1f, 1.0f, true); solid(at(0, 0), .95f, 4.6f);

    // Scratching-post towers: the landmarks you steer by.
    const float T[][2] = {{-11, 14}, {12, 17}, {-16, 34}, {17, 36}, {20, -9}, {-20, -8}, {15, -36}, {-13, -35}, {40, 22}, {-43, 14}, {45, -20}, {-46, -36}};
    int n = 0; for (auto& t : T) { Vec3 p = at(t[0], t[1]); put(PropType::TOWER, p, yawFromDir(-p), 1.f + .15f * (n % 3), n); solid(p, 1.75f * (1.f + .15f * (n % 3)), 6.2f * (1.f + .15f * (n % 3)), true); n++; }
    // Cardboard forts, climbable in steps.
    const float F[][3] = {{30, -30, .3f}, {-32, 34, -.5f}, {33, 6, 1.1f}, {-9, -48, .2f}, {-52, -8, .8f}};
    for (auto& f : F) {
        Vec3 c = at(f[0], f[1]); float y = f[2]; Xf m = xfYaw(y, c);
        auto bx = [&](Vec3 l, float s, float dy, int v) { Vec3 p = m.pt(l); p.y = terrain(p.x, p.z) - .1f + l.y; put(s > 1.7f ? PropType::BOX_BIG : PropType::BOX, p, y + dy, s, v); solidBox(p, s * .5f, s * .5f, y + dy, s * .86f, true); };
        bx({0, 0, 0}, 2.6f, 0, 0); bx({2.5f, 0, .3f}, 1.6f, .3f, 1); bx({-1.f, 0, 2.6f}, 2.f, -.2f, 2); bx({.2f, 2.2f, 0}, 1.5f, .4f, 1); bx({3.9f, 0, 1.2f}, .95f, .7f, 0);
        chestSpots.push_back(m.pt({-3, 0, -2}));
    }
    for (auto [x, z, s, v] : {std::tuple{-7.f, -9.f, 1.5f, 0}, {9.f, 9.f, 1.1f, 1}, {26.f, -14.f, 1.9f, 2}, {-26.f, 14.f, 1.6f, 1}, {8.f, 44.f, 1.3f, 0}, {-40.f, -46.f, 2.f, 2}, {50.f, 6.f, 1.5f, 0}}) { Vec3 p = at(x, z); put(PropType::YARN, p, x, s, v); solid(p, s * .92f, s * 1.75f, true); }
    for (auto [x, z, yw] : {std::tuple{-24.f, -32.f, .6f}, {38.f, 34.f, -2.4f}, {-44.f, 30.f, 2.2f}, {48.f, -8.f, -1.5f}}) { Vec3 p = at(x, z); put(PropType::HOUSE, p, yw, 1, n++); solid(p, .55f, 5.f); }
    for (auto [x, z, pw] : {std::tuple{8.f, -11.f, 14.f}, {-20.f, 20.f, 15.f}, {24.f, 16.f, 16.f}, {-28.f, -26.f, 15.f}, {36.f, -34.f, 15.f}, {-6.f, 32.f, 14.f}, {46.f, 8.f, 15.f}}) { Vec3 p = at(x, z); put(PropType::CUSHION, p, x, 1, n++); cushions.push_back({p, 1.45f, pw}); }
    for (float z : {-52.f, -40.f, -30.f, 8.f, 20.f, 32.f, 42.f}) for (int s : {-1, 1}) { float x = s * 4.6f; for (int k = 0; k < 20 && path(x, z) > -1.3f; k++) x += s * .4f; Vec3 p = at(x, z); put(PropType::LAMP, p, s > 0 ? -PI / 2 : PI / 2); solid(p, .22f, 3); }
    put(PropType::SIGN, at(4.4f, -9.4f), PI + .3f); put(PropType::SAUCER, at(-6.5f, 5.5f)); put(PropType::FISHBOWL, at(6.3f, -5.2f)); solid(at(6.3f, -5.2f), .8f, 1.3f, true);
    for (auto [x, z] : {std::pair{14.f, -4.f}, {-15.f, -3.f}, {10.f, 28.f}, {-10.f, 24.f}, {28.f, 38.f}, {-38.f, -12.f}, {12.f, -44.f}, {52.f, 18.f}, {-24.f, 46.f}}) chestSpots.push_back(at(x, z));

    // Castle walls and keep are solid; the drawbridge plaza in front stays open.
    solidBox({0, 0, 63}, 30, 5, 0, 12, false);
    for (int s : {-1, 1}) { solid({s * 13.f, 0, 57}, 3.6f, 14); solid({s * 27.f, 0, 56}, 3.4f, 12); solidBox({s * 20.f, 0, 57}, 5, 1.6f, 0, 7, false); }

    auto freeAt = [&](float x, float z, float gap) {
        if (path(x, z) > -gap || plaza(x, z) > -gap || river(x, z) < 4.2f + gap) return false;
        if (z > 46 && std::fabs(x) < 34) return false;
        for (auto& k : colliders) if (lengthXZ(Vec3{x, 0, z} - k.c) < (k.r > 0 ? k.r : std::max(k.hx, k.hz) * 1.3f) + gap) return false;
        for (auto& c : cushions) if (lengthXZ(Vec3{x, 0, z} - c.pos) < c.r + gap) return false;
        return true;
    };
    for (int i = 0, got = 0; i < 900 && got < 92; i++) { // trees inside the wall thicken toward the edge
        float a = r.range(0, TAU), d = 14 + 45 * std::sqrt(r.f()); if (r.f() > smooth(8, 56, d) + .1f) continue; float x = std::sin(a) * d, z = std::cos(a) * d; if (!freeAt(x, z, 1.7f)) continue;
        float s = r.range(.85f, 1.35f); int k = r.i(12); put(k == 0 ? PropType::TREE_PINK : k < 3 ? PropType::PINE : PropType::TREE, at(x, z), r.range(0, TAU), s, r.i(3)); solid(at(x, z), .42f * s, 3.2f); got++;
    }
    for (int i = 0; i < 230; i++) { float a = r.range(0, TAU), d = r.range(66.5f, 98); float x = std::sin(a) * d, z = std::cos(a) * d; if (z > 52 && std::fabs(x) < 36 && z < 74) continue; int k = r.i(10); put(k == 0 ? PropType::TREE_PINK : k < 4 ? PropType::PINE : PropType::TREE, at(x, z), r.range(0, TAU), r.range(1.1f, 1.9f), r.i(3)); }
    for (int i = 0; i < 60; i++) { float x = r.range(-58, 58), z = r.range(-58, 58); if (lengthXZ({x, 0, z}) > 59 || !freeAt(x, z, .8f)) continue; put(PropType::BUSH, at(x, z), r.range(0, TAU), r.range(.7f, 1.3f), r.i(3)); }
    for (int i = 0; i < 46; i++) { float x = r.range(-58, 58), z = r.range(-58, 58); if (lengthXZ({x, 0, z}) > 59 || !freeAt(x, z, .9f)) continue; float s = r.range(.4f, 1.2f); put(PropType::ROCK, at(x, z), r.range(0, TAU), s, r.i(3)); if (s > .75f) solid(at(x, z), s * .8f, s * .9f, true); }
    for (int i = 0; i < 150; i++) { float x = r.range(-59, 59), z = r.range(-59, 59); if (lengthXZ({x, 0, z}) > 60 || path(x, z) > -.4f || plaza(x, z) > -.4f || river(x, z) < 5) continue; int c = 3 + r.i(5), v = r.i(4); for (int k = 0; k < c; k++) { float fx = x + r.range(-1.3f, 1.3f), fz = z + r.range(-1.3f, 1.3f); put(PropType::FLOWER, at(fx, fz), r.range(0, TAU), r.range(.7f, 1.2f), v); } }
    for (int i = 0; i < 2100; i++) { float x = r.range(-62, 62), z = r.range(-62, 62); if (lengthXZ({x, 0, z}) > 62 || path(x, z) > -.3f || plaza(x, z) > -.3f || river(x, z) < 5 || noise2(x * .16f + 9, z * .16f) < .36f) continue; put(PropType::GRASS, at(x, z), r.range(0, TAU), r.range(.7f, 1.4f), r.i(3)); }
    for (int i = 0; i < 30; i++) { float x = r.range(-56, 56), z = r.range(-56, 56); if (lengthXZ({x, 0, z}) > 58 || !freeAt(x, z, .5f)) continue; put(PropType::MUSHROOM, at(x, z), r.range(0, TAU), r.range(.6f, 1.2f), r.i(2)); }
    for (int i = 0; i < 90; i++) { float x = r.range(-62, 62), z = riverZ(x) + (r.chance(.5f) ? 1 : -1) * r.range(3.4f, 4.6f); if (path(x, z) > -1.5f) continue; put(PropType::CATTAIL, at(x, z), r.range(0, TAU), r.range(.7f, 1.2f)); }
    for (int i = 0; i < 26; i++) { float x = r.range(-60, 60), z = riverZ(x) + r.range(-1.6f, 1.6f); if (std::fabs(x) < 4 || std::fabs(x + 34) < 4) continue; put(PropType::LILY, {x, WATER + .05f, z}, r.range(0, TAU), r.range(.6f, 1.1f), r.i(3)); }

    const int W = 60; // ring wall
    for (int i = 0; i < W; i++) { float a = i * TAU / W, x = std::sin(a) * 63.4f, z = std::cos(a) * 63.4f; if (z > 50 && std::fabs(x) < 34) continue; if (river(x, z) < 4) continue; put(i % 6 == 0 ? PropType::WALL_TOWER : PropType::WALL, {x, terrain(x * .965f, z * .965f), z}, a, 1, i); }
}

void World::buildArena() {
    radius = 17.5f; Rng r(11); auto at = [&](float x, float z) { return Vec3{x, terrain(x, z), z}; };
    auto put = [&](PropType t, Vec3 p, float yaw = 0, float s = 1, int v = 0) { props.push_back({t, p, yaw, s, v}); };
    put(PropType::ISLE, {0, 0, 0});
    for (int i = 0; i < 4; i++) { float a = PI / 4 + i * PI / 2; Vec3 p = at(std::sin(a) * 11.5f, std::cos(a) * 11.5f); put(PropType::POST, p, a + PI, 1, i); solid(p, .8f, 3.3f, true); }
    for (int i = 0; i < 2; i++) { float s = i ? 1.f : -1.f; Vec3 p = at(s * 8.8f, 0); put(PropType::BOX_BIG, p, .3f * s, 1.9f, i); solidBox(p, .95f, .95f, .3f * s, 1.63f, true); }
    for (int i = 0; i < 2; i++) { float s = i ? 1.f : -1.f; Vec3 p = at(0, s * 11.5f); put(PropType::CUSHION, p, 0, 1, i); cushions.push_back({p, 1.45f, 14}); }
    for (int i = 0; i < 60; i++) { float a = r.range(0, TAU), d = r.range(9, 16.4f); put(i % 5 ? PropType::GRASS : PropType::FLOWER, at(std::sin(a) * d, std::cos(a) * d), a, r.range(.7f, 1.2f), r.i(3)); }
}
