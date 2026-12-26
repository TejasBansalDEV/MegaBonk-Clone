#include "cat.hpp"

const char* COAT_NAMES[COATS] = {"Smudge", "Marmalade", "Snowball", "Tuxedo", "Patches", "Duchess", "Stormy", "Cosmo"};
const char* HAT_NAMES[HATS] = {"No hat", "Crown", "Wizard", "Straw hat", "Flowers", "Froggy", "Party hat", "Viking"};
const char* SCARF_NAMES[SCARVES] = {"Cherry", "Ocean", "Mint", "Sunny", "Grape", "Peach", "Snow", "Night"};
const Color SCARF_COLORS[SCARVES] = {rgb(0xd8202c), rgb(0x2a7de0), rgb(0x2fc48f), rgb(0xf6b820), rgb(0x8a4be0), rgb(0xff8f6b), rgb(0xeef2f6), rgb(0x2b3350)};
const char* BLADE_NAMES[BLADES] = {"Old Faithful", "Frozen Tuna", "Moon Crystal", "Baguette", "Royal Scoop", "Big Fork"};

struct Coat { uint32_t base, dark, light, inner, eye, nose; };
static const Coat C[COATS] = {
    {0x342d2c, 0x201c1d, 0x9a6238, 0xa77468, 0xd6e04a, 0x5a3b3a}, {0xf2953a, 0xc96a1c, 0xffe9c6, 0xffb9a6, 0x86d14b, 0xe5796f}, {0xf6f4ef, 0xd5d3d8, 0xffffff, 0xffc0c4, 0x5fb9f2, 0xf59aa4}, {0x2a2a33, 0x1c1c24, 0xfafafa, 0xd69a9a, 0x7fdc6a, 0xe08c90},
    {0xfaf4ea, 0x3a3230, 0xf09a3e, 0xffc0b4, 0xf2c33d, 0xf08c8c}, {0xf0e0c6, 0x5b4236, 0xfff4e0, 0x8a6658, 0x55b8ff, 0x4a332b}, {0x8d95a3, 0x5d6573, 0xe4e8ee, 0xe8b4b4, 0xf4cf4b, 0xd98a90}, {0x2c2358, 0x1a1540, 0x7a4fd0, 0xff8fd0, 0x7df9ff, 0xff9ad8}};
enum Part { HEAD, BODY, LIMB, PAW, TAIL, EAR };

static ColorFn fur(int k, Part part, float tip = 0) {
    return [=](Vec3 p, Vec3 n) {
        const Coat& c = C[k]; Color b = rgb(c.base), d = rgb(c.dark), l = rgb(c.light); float nz = noise3(p * 9.f + Vec3{k * 7.f, (int)part * 5.f, 3}), nz2 = noise3(p * 17.f + Vec3{9, k * 3.f, (int)part * 2.f});
        bool belly = part == BODY && n.z > .35f && std::fabs(p.x) < .10f, muzzle = part == HEAD && p.z > .10f && p.y < -.02f && std::fabs(p.x) < .16f;
        switch (k) {
        case 0: { Color o = mix(b, d, nz2 > .55f); if (nz > .60f) o = mix(l, rgb(0x6d4327), nz2); if (part == HEAD && p.x > .04f && p.y > .05f && nz2 > .45f) o = rgb(0x8a5733); if (belly) o = mix(o, rgb(0x6b5a50), .5f); return o; }
        case 1: case 6: { float s = std::sin((part == HEAD ? std::fabs(p.x) * 30 + p.y * 10 : part == LIMB ? p.y * 42 : part == TAIL ? p.z * 44 : p.y * 26 + std::fabs(p.x) * 9) + nz * 2.2f); Color o = s > .35f ? d : b; if (belly || muzzle || part == PAW) o = l; if (part == HEAD && p.y > .1f && p.z > .05f && std::fabs(p.x) < .035f) o = d; return o; }
        case 2: return mix(b, d, nz > .62f ? .55f : 0);
        case 3: { if (muzzle || part == PAW || (part == BODY && n.z > .2f && std::fabs(p.x) < .13f) || (part == HEAD && p.z > .15f && std::fabs(p.x) < .035f + std::max(0.f, -p.y) * .3f) || (part == TAIL && tip > .8f)) return l; return mix(b, d, nz); }
        case 4: { if (part == PAW || muzzle || belly) return b; float a = noise3(p * 5.2f + Vec3{2.f + (int)part, 8, 1}); return a > .58f ? l : a < .40f ? d : b; }
        case 5: { float t = part == EAR || part == PAW ? 1 : part == TAIL ? .35f + tip * .65f : part == LIMB ? sat(-p.y * 4.5f - .1f) : part == HEAD ? smooth(.25f, .02f, length(Vec3{p.x * 1.05f, p.y + .05f, (p.z - .26f) * .9f})) : 0; return mix(belly ? l : b, d, t); }
        default: { Color o = mix(b, d, nz > .5f); if (nz2 > .60f) o = mix(o, l, .75f); if (noise3(p * 13.f + Vec3{4, 4, 4}) > .72f) o = rgb(0xff6fc8); return o; }
        }
    };
}
static void furOn(MeshBuilder& m, int k, Part p, float tip = 0) { m.paint = fur(k, p, tip); m.glow = k == 7 ? .10f : 0; m.jitter = .045f; }

static MeshBuilder eyeMesh(int k, int kind) {
    MeshBuilder m; const Coat& c = C[k];
    for (int s : {-1, 1}) {
        m.push(xfMove({s * .124f, .018f, .232f}) * xfEuler(-.06f, s * .40f, 0));
        if (kind == 0) {
            m.color(0x15131a, 0, 0); m.disc({0, 0, 0}, .083f, .092f, .03f, 12); m.color(c.eye, .28f, 0); m.disc({0, -.002f, .012f}, .071f, .080f, .02f, 12);
            m.color(0x0d0c12, 0, 0); m.disc({s * -.006f, 0, .020f}, .032f, .066f, .02f, 8); m.color(0xffffff, .5f, 0); m.disc({.024f, .034f, .029f}, .017f, .020f, .012f, 6); m.disc({-.022f, -.034f, .029f}, .009f, .010f, .012f, 5);
        } else if (kind == 1) { // happy arches
            m.color(k == 0 || k == 3 || k == 7 ? c.eye : 0x2a2028, k == 7 ? .3f : 0, 0); for (int i = 0; i < 5; i++) { float a0 = PI * (i / 5.f), a1 = PI * ((i + 1) / 5.f), r = .066f; Vec3 a{std::cos(a0) * r, std::sin(a0) * r - .02f, .014f}, b{std::cos(a1) * r, std::sin(a1) * r - .02f, .014f}; m.push(xfLook(b - a, (a + b) * .5f, {0, 0, 1})); m.box({}, {.022f, .02f, length(b - a) * 1.2f}); m.pop(); }
        } else { // knocked silly
            m.color(k == 0 || k == 3 || k == 7 ? 0xf4f0e4 : 0x2a2028, 0, 0); for (int q : {-1, 1}) { m.push(xfEuler(0, 0, q * PI / 4, {0, 0, .012f})); m.box({}, {.12f, .024f, .02f}); m.pop(); }
        }
        m.pop();
    }
    return m;
}

static void bladeSlab(MeshBuilder& m, const std::vector<Vec2>& half, float t, uint32_t core, uint32_t edge, float glow = 0) { // half: (halfWidth, y)
    for (size_t i = 0; i + 1 < half.size(); i++) for (int s : {-1, 1}) for (int f : {-1, 1}) {
        float w0 = half[i].x, w1 = half[i + 1].x, y0 = half[i].y, y1 = half[i + 1].y, r0 = w0 * .62f, r1 = w1 * .62f; Vec3 a{0, y0, f * t}, b{s * r0, y0, f * t}, c{s * r1, y1, f * t}, d{0, y1, f * t}, e{s * w0, y0, 0}, g{s * w1, y1, 0};
        auto q = [&](Vec3 p0, Vec3 p1, Vec3 p2, Vec3 p3) { Vec3 n = cross(p1 - p0, p2 - p0); if (dot(n, n) < 1e-12f) n = cross(p2 - p0, p3 - p0); if (n.z * f < 0) m.quad(p0, p3, p2, p1); else m.quad(p0, p1, p2, p3); };
        m.color(core, glow, .03f); q(a, b, c, d); m.color(edge, glow, .03f); q(b, e, g, c);
    }
}
static void hilt(MeshBuilder& m, uint32_t gold, uint32_t grip, uint32_t gem) {
    m.color(grip); m.cyl({0, -.17f, 0}, .034f, .034f, .30f, 6); m.color(gold, .06f); m.ball({0, -.21f, 0}, {.062f, .062f, .062f}, 1);
    m.box({0, .15f, 0}, {.20f, .085f, .10f}, .02f); for (int s : {-1, 1}) { m.push(xfEuler(0, 0, s * .28f, {s * .165f, .165f, 0})); m.box({}, {.17f, .07f, .08f}, .015f); m.pop(); m.box({s * .255f, .205f, 0}, {.06f, .10f, .085f}, .015f); }
    m.color(gem, .35f); m.push(xfMove({0, .15f, 0})); m.ball({}, {.045f, .045f, .066f}, 0); m.pop();
}
static MeshBuilder makeBlade(int k) {
    MeshBuilder m(31 + k);
    if (k == 0) { hilt(m, 0xf0b429, 0x6b3f22, 0xe23b3b); bladeSlab(m, {{.135f, .19f}, {.150f, .6f}, {.155f, 1.18f}, {.150f, 1.40f}, {0, 1.68f}}, .034f, 0xaebccb, 0xe9f0f6); m.color(0x5d6d80, 0, 0); for (auto [x, y, r] : {std::tuple{.05f, .92f, .6f}, {.015f, .85f, -.5f}, {.055f, .78f, .7f}}) for (int f : {-1, 1}) { m.push(xfEuler(0, 0, r, {x, y, f * .035f})); m.box({}, {.09f, .012f, .006f}); m.pop(); } }
    else if (k == 1) { // a tuna, frozen solid
        m.color(0xe9f7ff); m.cyl({0, -.2f, 0}, .036f, .036f, .3f, 6); m.color(0x8fd6f2, .08f); m.extrude({{-.18f, -.32f}, {-.02f, -.20f}, {.02f, -.20f}, {.18f, -.32f}, {.06f, -.12f}, {-.06f, -.12f}}, .04f);
        m.paint = [](Vec3 p, Vec3 n) { return p.x < -.05f ? rgb(0xe6f2f7) : mix(rgb(0x3f7fa8), rgb(0x5fb3d3), noise3(p * 14.f)); }; m.jitter = .06f; m.loft({{{0, .06f, 0}, .05f, .03f}, {{0, .3f, 0}, .12f, .06f}, {{0, .7f, 0}, .20f, .10f}, {{0, 1.05f, 0}, .185f, .10f}, {{0, 1.35f, 0}, .11f, .07f}, {{0, 1.5f, 0}, .03f, .03f}}, 8);
        m.color(0x2c6188); m.extrude({{.16f, .55f}, {.34f, .62f}, {.18f, .95f}}, .03f); m.extrude({{-.15f, .6f}, {-.27f, .55f}, {-.17f, .82f}}, .03f); for (int f : {-1, 1}) { m.color(0xffffff, 0, 0); m.disc({.05f, 1.2f, f * .085f}, .042f, .042f, .02f, 8); m.color(0x101018, 0, 0); m.disc({.05f, 1.2f, f * .095f}, .022f, .022f, .02f, 6); }
        m.color(0xd8f6ff, .22f, .03f); for (int i = 0; i < 6; i++) m.ball({m.rng.range(-.15f, .15f), .35f + i * .15f, m.rng.range(-.08f, .08f)}, {.05f, .05f, .05f}, 0);
    } else if (k == 2) { hilt(m, 0xdfe6f5, 0x3b3270, 0xff8fe4); bladeSlab(m, {{.10f, .19f}, {.17f, .45f}, {.12f, .9f}, {.15f, 1.25f}, {0, 1.68f}}, .05f, 0x9b6bff, 0xd7b8ff, .55f); }
    else if (k == 3) { // breakfast of champions
        m.paint = [](Vec3 p, Vec3 n) { float s = std::sin(p.y * 24 + p.x * 9); return s > .72f && n.z > -.2f ? rgb(0xfbe3b0) : mix(rgb(0xd99243), rgb(0xb8702b), noise3(p * 8.f)); }; m.jitter = .05f; m.loft({{{0, -.24f, 0}, .03f, .03f}, {{0, -.18f, 0}, .06f, .05f}, {{0, .1f, 0}, .085f, .07f}, {{0, .4f, 0}, .125f, .1f}, {{0, 1.2f, 0}, .13f, .1f}, {{0, 1.5f, 0}, .09f, .08f}, {{0, 1.62f, 0}, .02f, .02f}}, 8); m.color(0xf4efe6); m.cyl({0, -.1f, 0}, .092f, .1f, .2f, 8); m.color(0xd8202c); m.cyl({0, -.02f, 0}, .099f, .101f, .04f, 8);
    } else if (k == 4) { // the litter scoop of legend
        m.color(0xf0b429, .08f); m.cyl({0, -.24f, 0}, .045f, .045f, .7f, 7); m.ball({0, -.26f, 0}, {.065f, .065f, .065f}, 1); m.color(0xe23b3b, .3f); m.ball({0, .42f, .03f}, {.05f, .05f, .05f}, 0); m.color(0xffcf4a, .06f, .03f); m.box({0, .52f, 0}, {.46f, .1f, .09f}, .02f); for (int i = 0; i < 5; i++) m.box({(i - 2) * .1f, .98f, 0}, {.052f, .86f, .05f}, .01f); for (int s : {-1, 1}) m.box({s * .235f, .95f, .02f}, {.05f, .85f, .11f}, .012f); m.box({0, 1.4f, 0}, {.5f, .08f, .06f}, .02f); m.box({0, .85f, 0}, {.46f, .04f, .045f}); m.box({0, 1.14f, 0}, {.46f, .04f, .045f});
    } else { m.color(0xd6dee8, .02f, .03f); m.cyl({0, -.22f, 0}, .03f, .042f, 1.02f, 7); m.box({0, .86f, 0}, {.34f, .16f, .055f}, .03f); for (int i = 0; i < 4; i++) { m.push(xfMove({(i - 1.5f) * .098f, .9f, 0})); m.cyl({}, .032f, .012f, .68f, 5); m.pop(); } m.color(0x3f8fe0); m.cyl({0, -.24f, 0}, .05f, .046f, .32f, 7); }
    return m;
}
static MeshBuilder makeHat(int k) { // origin: crown of the head, between the ears
    MeshBuilder m(61 + k);
    if (k == 1) { m.color(0xffc933, .12f); for (int i = 0; i < 8; i++) { float a = i * TAU / 8, b = (i + 1) * TAU / 8, r = .135f; Vec3 p{std::sin(a) * r, 0, std::cos(a) * r}, q{std::sin(b) * r, 0, std::cos(b) * r}, u{0, .07f, 0}; Vec3 t = (p + q) * .56f + Vec3{0, .17f, 0}; m.quad(p, q, q + u, p + u); m.quad(q, p, p + u, q + u); m.tri(p + u, q + u, t); m.tri(q + u, p + u, t); } m.color(0xe23b3b, .3f); for (int i = 0; i < 4; i++) { float a = PI / 8 + i * PI / 2; m.ball({std::sin(a) * .132f, .04f, std::cos(a) * .132f}, {.026f, .026f, .026f}, 0); } }
    else if (k == 2) { m.color(0x5a45c8); m.lathe({{0, -.01f}, {.30f, -.02f}, {.30f, .01f}, {.16f, .03f}, {.115f, .2f}}, 9); m.push(xfEuler(-.25f, 0, .12f, {0, .19f, 0})); m.cyl({}, .117f, .062f, .16f, 8); m.push(xfEuler(-.5f, 0, .3f, {0, .15f, 0})); m.cone({}, .064f, .19f, 7); m.pop(); m.pop(); m.color(0xf4b52e, .1f); m.cyl({0, .025f, 0}, .163f, .152f, .05f, 9); m.push(xfEuler(-.12f, 0, 0, {0, .13f, .14f})); m.color(0xffe27a, .4f, 0); std::vector<Vec2> st; for (int i = 0; i < 10; i++) { float a = i * PI / 5, r = i & 1 ? .02f : .046f; st.push_back({std::sin(a) * r, std::cos(a) * r}); } m.extrude(st, .02f); m.pop(); }
    else if (k == 3) { m.color(0xf0cf78, 0, .09f); m.lathe({{0, 0}, {.36f, -.045f}, {.36f, -.02f}, {.17f, .03f}, {.155f, .13f}, {.10f, .165f}, {0, .17f}}, 12); m.color(0xd8483c); m.cyl({0, .035f, 0}, .174f, .165f, .045f, 12); }
    else if (k == 4) { static const uint32_t F[] = {0xff8fb8, 0xffffff, 0xffd34d, 0xb58cff, 0xff7a6b}; for (int i = 0; i < 9; i++) { float a = i * TAU / 9; Vec3 c{std::sin(a) * .185f, .0f, std::cos(a) * .165f}; m.color(0x4fa64a); m.ball(c - Vec3{0, .02f, 0}, {.045f, .025f, .045f}, 0); m.color(F[i % 5], .05f); for (int j = 0; j < 5; j++) { float b = j * TAU / 5; m.ball(c + Vec3{std::sin(b) * .035f, .02f, std::cos(b) * .035f}, {.027f, .018f, .027f}, 0); } m.color(0xffe169, .1f); m.ball(c + Vec3{0, .035f, 0}, {.02f, .018f, .02f}, 0); } }
    else if (k == 5) { m.color(0x5fc65a); m.sculpt(1, [](Vec3 n) { return Vec3{n.x * .27f, std::max(n.y, -.25f) * .16f - .02f, n.z * .24f}; }); for (int s : {-1, 1}) { m.color(0x5fc65a); m.ball({s * .13f, .13f, .1f}, {.075f, .075f, .07f}, 1); m.color(0xffffff, .1f, 0); m.disc({s * .13f, .135f, .165f}, .05f, .05f, .02f, 9); m.color(0x1a1a22, 0, 0); m.disc({s * .13f, .135f, .177f}, .026f, .028f, .02f, 7); } }
    else if (k == 6) { m.paint = [](Vec3 p, Vec3) { return std::sin(p.y * 40 + std::atan2(p.x, p.z) * 1) > 0 ? rgb(0xff5fa2) : rgb(0x47c9f2); }; m.jitter = .02f; for (int i = 0; i < 6; i++) { float r0 = .125f * (1 - i / 6.f), r1 = .125f * (1 - (i + 1) / 6.f); m.lathe({{r0, i * .055f}, {r1, (i + 1) * .055f}}, 10); } m.color(0xffe169, .15f); m.ball({0, .35f, 0}, {.05f, .05f, .05f}, 1); }
    else if (k == 7) { m.color(0x9aa7b8); m.sculpt(1, [](Vec3 n) { return Vec3{n.x * .205f, std::max(n.y, -.05f) * .17f, n.z * .195f}; }); m.color(0xf0b429, .06f); m.cyl({0, -.02f, 0}, .215f, .21f, .05f, 12); m.box({0, .07f, 0}, {.04f, .2f, .41f}, .01f); m.color(0xfff1d6); for (int s : {-1, 1}) { m.push(xfEuler(0, 0, -s * 1.1f, {s * .19f, .05f, 0})); m.cyl({}, .055f, .04f, .11f, 6); m.push(xfEuler(0, 0, s * .8f, {0, .10f, 0})); m.cone({}, .042f, .16f, 6); m.pop(); m.pop(); } }
    return m;
}

void CatRig::build(Renderer& r) {
    for (int k = 0; k < COATS; k++) {
        Set& s = set[k]; const Coat& c = C[k];
        { MeshBuilder m(3); furOn(m, k, BODY); m.loft({{{0, -.13f, .0f}, .085f, .08f}, {{0, -.07f, .0f}, .150f, .135f}, {{0, .03f, .005f}, .165f, .145f}, {{0, .14f, .01f}, .145f, .125f}}, 9); s.hips = r.add(m); }
        { MeshBuilder m(4); furOn(m, k, BODY); m.loft({{{0, -.05f, 0}, .135f, .115f}, {{0, .06f, .008f}, .152f, .132f}, {{0, .17f, .005f}, .172f, .138f}, {{0, .26f, -.005f}, .145f, .115f}, {{0, .33f, -.005f}, .085f, .08f}}, 9); s.chest = r.add(m); }
        { MeshBuilder m(5); furOn(m, k, HEAD);
          m.sculpt(2, [](Vec3 n) { float cheek = 1 + .13f * smooth(.25f, -.45f, n.y) * smooth(.95f, .3f, std::fabs(n.y)) * std::fabs(n.x), top = n.y > .5f ? 1 - (n.y - .5f) * .26f : 1; return Vec3{n.x * .305f * cheek, n.y * .25f * top, n.z * .262f - .01f}; });
          m.ball({0, -.082f, .205f}, {.115f, .078f, .092f}, 1); for (int q : {-1, 1}) m.ball({q * .045f, -.072f, .262f}, {.056f, .046f, .046f}, 1);
          for (int q : {-1, 1}) for (int j = 0; j < 2; j++) { Vec3 a{q * .27f, -.045f - j * .055f, .075f}, b{q * .24f, -.10f - j * .055f, .13f}, d{q * .23f, -.06f - j * .055f, -.03f}, t{q * (.375f - j * .035f), -.125f - j * .05f, .04f}; if (q > 0) { m.tri(a, b, t); m.tri(b, d, t); m.tri(d, a, t); } else { m.tri(b, a, t); m.tri(d, b, t); m.tri(a, d, t); } }
          m.color(c.nose, 0, .02f); m.push(xfMove({0, -.036f, .302f})); m.extrude({{-.034f, .018f}, {.034f, .018f}, {0, -.022f}}, .03f); m.pop(); m.color(0x241a1e, 0, 0); m.box({0, -.075f, .306f}, {.008f, .035f, .01f});
          for (int q : {-1, 1}) { m.push(xfEuler(0, 0, q * .6f, {q * .018f, -.096f, .303f})); m.box({}, {.038f, .009f, .01f}); m.pop(); }
          m.color(k == 2 || k == 4 || k == 5 ? 0xbfb6b0 : 0xf2f2f2, .05f, 0); for (int q : {-1, 1}) for (int j = 0; j < 3; j++) { m.push(xfEuler(0, q * (.55f - j * .02f), q * (.20f - j * .20f), {q * .085f, -.062f - j * .018f, .262f})); m.box({q * .13f, 0, 0}, {.26f, .0065f, .0065f}); m.pop(); }
          s.head = r.add(m); }
        for (int q : {-1, 1}) { MeshBuilder m(6); furOn(m, k, EAR); Vec3 a{-.088f, -.03f, .035f}, b{.088f, -.03f, .035f}, d{0, -.03f, -.06f}, t{q * .03f, .265f, -.012f}; m.tri(b, d, t); m.tri(d, a, t); Vec3 cc = (a + b + t) / 3; auto in = [&](Vec3 v) { return cc + (v - cc) * .68f + Vec3{0, 0, -.012f}; }; Vec3 ia = in(a), ib = in(b), it = in(t); m.quad(a, b, ib, ia); m.quad(b, t, it, ib); m.quad(t, a, ia, it); m.color(c.inner, 0, .03f); m.tri(ia, ib, it); (q > 0 ? s.earL : s.earR) = r.add(m); }
        { MeshBuilder m(7); furOn(m, k, LIMB); m.loft({{{0, .045f, 0}, .035f, .035f}, {{0, 0, 0}, .068f, .066f}, {{0, -.10f, 0}, .060f, .060f}, {{0, -.225f, 0}, .046f, .048f}, {{0, -.25f, 0}, .025f, .025f}}, 7); s.armU = r.add(m); }
        { MeshBuilder m(8); furOn(m, k, LIMB); m.loft({{{0, .035f, 0}, .025f, .025f}, {{0, 0, 0}, .050f, .050f}, {{0, -.10f, 0}, .046f, .046f}, {{0, -.17f, 0}, .050f, .050f}}, 7); furOn(m, k, PAW); m.ball({0, -.205f, .008f}, {.066f, .062f, .070f}, 1); s.armF = r.add(m); }
        { MeshBuilder m(9); furOn(m, k, LIMB); m.loft({{{0, .07f, 0}, .05f, .06f}, {{0, 0, .005f}, .092f, .105f}, {{0, -.12f, .008f}, .080f, .088f}, {{0, -.255f, 0}, .054f, .056f}, {{0, -.285f, 0}, .03f, .03f}}, 7); s.legU = r.add(m); }
        { MeshBuilder m(10); furOn(m, k, LIMB); m.loft({{{0, .035f, 0}, .03f, .03f}, {{0, 0, 0}, .056f, .058f}, {{0, -.12f, -.006f}, .045f, .047f}, {{0, -.225f, 0}, .048f, .048f}}, 7); s.legF = r.add(m); }
        { MeshBuilder m(11); furOn(m, k, PAW); m.sculpt(1, [](Vec3 n) { return Vec3{n.x * .072f, std::max(n.y, -.62f) * .058f, n.z * .108f + .035f}; }); s.foot = r.add(m); }
        for (int t = 0; t < 3; t++) { MeshBuilder m(12 + t); furOn(m, k, TAIL, t / 2.f); m.paint = [k, t](Vec3 p, Vec3 n) { return fur(k, TAIL, t / 2.f)(p + Vec3{0, 0, -t * .37f}, n); }; m.loft({{{0, 0, .03f}, .034f, .034f}, {{0, 0, 0}, .05f, .05f}, {{0, 0, -.14f}, .05f, .05f}, {{0, 0, -.165f}, .03f, .03f}}, 6); s.tail[t] = r.add(m); }
        s.eye = r.add(eyeMesh(k, 0)); s.eyeHappy = r.add(eyeMesh(k, 1)); s.eyeDizzy = r.add(eyeMesh(k, 2));
    }
    { MeshBuilder m(20); m.color(0xffffff, 0, .06f); for (int i = 0; i < 9; i++) { float a = i * TAU / 9, b = (i + 1) * TAU / 9; auto P = [](float t, float r, float y) { return Vec3{std::sin(t) * r, y, std::cos(t) * r * .95f}; }; m.quad(P(a, .115f, -.055f), P(b, .115f, -.055f), P(b, .165f, 0), P(a, .165f, 0)); m.quad(P(a, .165f, 0), P(b, .165f, 0), P(b, .10f, .06f), P(a, .10f, .06f)); } m.tri({-.10f, -.02f, .135f}, {0, -.17f, .175f}, {.10f, -.02f, .135f}); m.tri({-.10f, -.02f, .135f}, {.10f, -.02f, .135f}, {0, .03f, .165f}); m.ball({0, .0f, -.15f}, {.05f, .045f, .04f}, 1); scarf = r.add(m); }
    { MeshBuilder m(21); m.color(0xffffff, 0, .05f); m.box({0, 0, .5f}, {1, .16f, 1.06f}); ribbon = r.add(m); }
    { MeshBuilder m(22); m.color(0x5e3a22); m.loft({{{0, -.03f, 0}, .172f, .152f}, {{0, .03f, 0}, .172f, .152f}}, 9); m.color(0xf0b429, .1f); m.box({0, 0, .15f}, {.075f, .065f, .03f}, .01f); m.color(0x5e3a22, 0, 0); m.box({0, 0, .16f}, {.035f, .03f, .025f}); m.color(0x7a4b2a); m.box({.155f, -.05f, .05f}, {.07f, .1f, .1f}, .02f); m.color(0x5e3a22); m.box({.165f, -.02f, .05f}, {.07f, .045f, .11f}, .012f); belt = r.add(m); }
    for (int i = 0; i < BLADES; i++) blade[i] = r.add(makeBlade(i));
    hat[0] = -1; for (int i = 1; i < HATS; i++) hat[i] = r.add(makeHat(i));
}

void Ribbon::step(Vec3 a, Vec3 wind, float seg, float dt) {
    if (!ready || length(p[0] - a) > 4) { for (int i = 0; i < N; i++) p[i] = q[i] = a + Vec3{0, -seg * i, 0}; ready = true; }
    dt = std::min(dt, .033f); p[0] = a; for (int i = 1; i < N; i++) { Vec3 v = (p[i] - q[i]) * .90f; q[i] = p[i]; p[i] += v + (Vec3{0, -9.f, 0} + wind * (.6f + i * .12f)) * (dt * dt); }
    for (int k = 0; k < 6; k++) for (int i = 0; i + 1 < N; i++) { Vec3 d = p[i + 1] - p[i]; float l = length(d) + 1e-5f; Vec3 c = d * ((l - seg) / l); if (i == 0) p[1] -= c; else { p[i] += c * .5f; p[i + 1] -= c * .5f; } }
}

struct Pose { Vec3 hips, hipsR, chest, head, legU[2], legF[2], hand[2], sword; float tailLift = .5f, tailCurl = .32f, tailWag = 1; }; // [0] = left, [1] = right; hands and sword are in body space
static Pose blend(const Pose& a, const Pose& b, float t) {
    Pose o; o.hips = lerp(a.hips, b.hips, t); o.hipsR = lerp(a.hipsR, b.hipsR, t); o.chest = lerp(a.chest, b.chest, t); o.head = lerp(a.head, b.head, t); for (int i = 0; i < 2; i++) { o.legU[i] = lerp(a.legU[i], b.legU[i], t); o.legF[i] = lerp(a.legF[i], b.legF[i], t); o.hand[i] = lerp(a.hand[i], b.hand[i], t); }
    o.sword = normalize(lerp(a.sword, b.sword, t)); o.tailLift = lerp(a.tailLift, b.tailLift, t); o.tailCurl = lerp(a.tailCurl, b.tailCurl, t); o.tailWag = lerp(a.tailWag, b.tailWag, t); return o;
}
static const float HIP_Y = .575f;

static Pose idlePose(float t) { // sword slung over the shoulder, gently breathing
    Pose p; float b = std::sin(t * 2.1f); p.hips = {.012f * std::sin(t * 1.05f), b * .008f, 0}; p.hipsR = {0, -.12f, 0}; p.chest = {.03f + b * .02f, -.06f, 0}; p.head = {-.02f - b * .015f, .16f * std::sin(t * .6f) * std::sin(t * .23f), .04f * std::sin(t * .8f)};
    p.legU[0] = {-.10f, .18f, .14f}; p.legF[0] = {.14f, 0, 0}; p.legU[1] = {.05f, -.20f, -.14f}; p.legF[1] = {.10f, 0, 0}; p.hand[0] = {-.075f, .30f + b * .008f, .235f}; p.hand[1] = {-.17f, .36f + b * .01f, .20f}; p.sword = normalize({-.42f, .72f, -.62f}); p.tailLift = .25f; p.tailCurl = .36f; return p;
}
static Pose runPose(float s, float lean) {
    Pose p; float sn = std::sin(s), cs = std::cos(s), b = std::fabs(std::cos(s)); p.hips = {0, b * .055f - .03f, 0}; p.hipsR = {.20f, sn * .14f, lean * .6f}; p.chest = {.16f, -sn * .26f, lean * .4f}; p.head = {-.28f + .04f * b, sn * .10f, -lean * .7f};
    for (int i = 0; i < 2; i++) { float q = i ? -1.f : 1.f; p.legU[i] = {-q * sn * 1.02f - .28f, 0, 0}; p.legF[i] = {.32f + 1.25f * std::max(0.f, q * cs), 0, 0}; }
    p.hand[0] = {.25f, .16f + .05f * std::fabs(sn), .12f - sn * .24f}; p.hand[1] = {-.33f, .10f + .02f * b, -.02f + sn * .03f}; p.sword = normalize({-.72f, -.10f + .05f * sn, -.66f}); p.tailLift = .10f; p.tailCurl = .16f; p.tailWag = 1.5f; return p;
}
static Pose airPose(float vy, float t) {
    Pose p; float up = sat(vy / 8 * .5f + .5f); p.hipsR = {lerp(-.10f, .16f, up), 0, 0}; p.chest = {lerp(-.08f, .10f, up), 0, 0}; p.head = {lerp(.18f, -.24f, up), 0, 0}; p.legU[0] = {lerp(-.55f, -1.25f, up), 0, .12f}; p.legF[0] = {lerp(.5f, 1.5f, up), 0, 0}; p.legU[1] = {lerp(-.15f, .35f, up), 0, -.12f}; p.legF[1] = {lerp(.35f, .7f, up), 0, 0};
    p.hand[0] = {.36f, lerp(.42f, .22f, up) + .02f * std::sin(t * 18), .08f}; p.hand[1] = {-.32f, lerp(.40f, .18f, up), .02f}; p.sword = normalize({-.55f, lerp(.55f, -.35f, up), -.6f}); p.tailLift = lerp(1.05f, -.2f, up); p.tailCurl = .10f; p.tailWag = 2; return p;
}
static Pose slidePose(float t) {
    Pose p; p.hips = {0, -.335f, -.06f}; p.hipsR = {-.62f, .35f, .10f}; p.chest = {.10f, .10f, 0}; p.head = {.42f, -.32f, 0}; p.legU[0] = {-1.02f, 0, .10f}; p.legF[0] = {.12f, 0, 0}; p.legU[1] = {-1.75f, 0, -.22f}; p.legF[1] = {1.75f, 0, 0};
    p.hand[0] = {.34f, .02f, -.20f}; p.hand[1] = {-.28f, .30f, -.10f}; p.sword = normalize({-.45f, .38f + .03f * std::sin(t * 25), -.8f}); p.tailLift = .85f; p.tailCurl = .10f; p.tailWag = 2.5f; return p;
}
static Pose koPose(float t) { Pose p; p.hips = {0, -.47f, 0}; p.hipsR = {-1.50f, 0, 0}; p.chest = {0, .04f * std::sin(t * 2), 0}; p.head = {.12f, .22f * std::sin(t * 1.7f), 0}; p.legU[0] = {-.25f, 0, .45f}; p.legF[0] = {.3f, 0, 0}; p.legU[1] = {-.55f, 0, -.42f}; p.legF[1] = {.85f, 0, 0}; p.hand[0] = {.42f, .32f, -.06f}; p.hand[1] = {-.42f, .30f, -.06f}; p.sword = normalize({-.9f, .25f, -.15f}); p.tailLift = 0; p.tailCurl = 0; p.tailWag = .4f; return p; }
static Pose cheerPose(float t) { Pose p = idlePose(t); float b = std::fabs(std::sin(t * 5)); p.hips.y = b * .16f; p.hipsR = {0, .12f * std::sin(t * 2.5f), 0}; p.chest = {-.12f, 0, .10f * std::sin(t * 5)}; p.head = {-.16f, 0, .14f * std::sin(t * 5)}; p.legU[0] = {-.4f * b, 0, .14f}; p.legF[0] = {.7f * b, 0, 0}; p.legU[1] = {-.4f * b, 0, -.14f}; p.legF[1] = {.7f * b, 0, 0}; p.hand[1] = {-.26f, .60f, .10f}; p.sword = normalize({-.18f, 1, .06f + .1f * std::sin(t * 5)}); p.hand[0] = {.34f, .52f + .06f * std::sin(t * 10), .12f}; p.tailLift = .9f; p.tailCurl = .22f; p.tailWag = 2.4f; return p; }
static Pose sleepPose(float t) { Pose p = koPose(t); p.hips = {0, -.44f, 0}; p.hipsR = {0, 0, 1.45f}; p.chest = {.55f, 0, .02f * std::sin(t * 1.6f)}; p.head = {.45f, 0, 0}; p.legU[0] = {-1.4f, 0, 0}; p.legF[0] = {1.6f, 0, 0}; p.legU[1] = {-1.2f, 0, 0}; p.legF[1] = {1.5f, 0, 0}; p.hand[0] = {.1f, .3f, .3f}; p.hand[1] = {-.08f, .34f, .28f}; p.tailLift = .1f; p.tailCurl = .3f; return p; }

CatAnim CatRig::fromPlayer(const Game& g, const Player& p, int id, CatSmooth& s, float dt) {
    CatAnim a; a.pos = p.pos; a.yaw = p.yaw; a.time = g.time + id * 3.7f; a.id = id; float hs = lengthXZ(p.vel); s.run = lerp(s.run, sat(hs / 6), damp(11, dt)); s.air = lerp(s.air, p.grounded ? 0 : 1, damp(p.grounded ? 20 : 13, dt)); s.slide = lerp(s.slide, p.sliding ? 1 : 0, damp(16, dt)); s.ko = lerp(s.ko, p.ko ? 1 : 0, damp(9, dt));
    a.run = s.run; a.air = s.air; a.slide = s.slide; a.ko = s.ko; a.stride = p.stride; a.lean = p.lean; a.vy = p.vel.y; a.land = p.landT < .28f ? bump(p.landT / .28f) : 0; if (p.swingT < p.swingDur + .16f && p.specialT <= 0) { a.swing = p.swingT / p.swingDur; a.combo = p.combo; a.swingYaw = clampf(wrapPi(p.attackYaw - p.yaw), -2.4f, 2.4f); }
    a.spin = p.specialT > 0 ? p.specialT : 0; a.hurt = p.hurtT < .3f ? 1 - p.hurtT / .3f : 0; a.flash = p.hurtT < .12f ? .75f : 0; a.spook = p.spookT < .9f ? 1 - smooth(.6f, .9f, p.spookT) : 0; a.stun = p.stun > 0; a.giant = p.giantT > 0 ? 1.65f * (p.giantT < .4f ? lerp(.6f, 1, p.giantT / .4f) : 1) : 1;
    if (g.phase == Phase::WON || (g.phase == Phase::MATCH_END && g.roundWinner == id) || (g.phase == Phase::ROUND_END && g.roundWinner == id) || (g.phase == Phase::BREAK && p.grounded && hs < .5f)) { a.mood = Mood::CHEER; } return a;
}

CatPoints CatRig::draw(Renderer& r, const Avatar& look, const CatAnim& a, Ribbon tails[2], float dt) const {
    const Set& s = set[look.coat % COATS]; float t = a.time; Pose p = idlePose(t);
    if (a.mood == Mood::CHEER) p = cheerPose(t); else if (a.mood == Mood::SLEEP) p = sleepPose(t);
    if (a.run > .01f) p = blend(p, runPose(a.stride, a.lean), a.run); if (a.air > .01f) p = blend(p, airPose(a.vy, t), a.air); if (a.slide > .01f) p = blend(p, slidePose(t), a.slide);
    float yaw = a.yaw, puff = 1, eyeOpen = 1;
    if (a.swing >= 0) { // three-hit combo: sweep left, sweep right, full spin
        float u = a.swing, w = 1 - smooth(1.f, 1.35f, u), k = easeInOut(sat((u - .16f) / .5f)); Pose q = p; float ang; if (a.combo == 0) ang = lerp(-2.1f, 1.7f, k); else if (a.combo == 1) ang = lerp(1.9f, -1.9f, k); else { ang = -1.2f; yaw += TAU * easeInOut(sat((u - .05f) / .85f)); }
        float A = ang + (a.combo == 2 ? 0 : a.swingYaw); q.sword = normalize({std::sin(A), a.combo == 1 ? .30f - k * .35f : -.05f + .28f * (1 - k), std::cos(A)}); q.chest = {.12f, clampf(A * .42f, -.9f, .9f), 0}; q.head = {-.05f, clampf(a.swingYaw * .5f - A * .18f, -.8f, .8f), 0}; Vec3 h{std::sin(A * .72f) * .30f, .25f, .06f + std::cos(A * .72f) * .27f}; q.hand[1] = h; q.hand[0] = h - q.sword * .11f; q.hipsR.y += clampf(A * .15f, -.3f, .3f);
        p = blend(p, q, w);
    }
    if (a.spin > 0) { yaw += a.spin * 21; Pose q = p; q.sword = normalize({-1, .04f, .15f}); q.hand[1] = {-.42f, .28f, .06f}; q.hand[0] = {.40f, .32f, .02f}; q.chest = {.05f, 0, 0}; q.hipsR = {.05f, 0, 0}; q.head = {-.1f, 0, 0}; q.tailLift = .35f; q.tailCurl = 0; p = blend(p, q, sat(a.spin * 4)); eyeOpen = 1; }
    if (a.hurt > 0) { p.chest.x -= .5f * a.hurt; p.head.x -= .3f * a.hurt; p.hand[0] = lerp(p.hand[0], {.4f, .45f, .1f}, a.hurt * .7f); }
    if (a.spook > 0) { Pose q = airPose(6, t); q.hand[0] = {.40f, .50f, .10f}; q.hand[1] = {-.40f, .50f, .10f}; q.legU[0] = {-.3f, 0, .55f}; q.legU[1] = {-.3f, 0, -.55f}; q.legF[0] = q.legF[1] = {.1f, 0, 0}; q.tailLift = 1.35f; q.tailCurl = .02f; q.head = {-.35f, .25f * std::sin(t * 40), 0}; p = blend(p, q, a.spook); puff = 1 + a.spook * .95f; eyeOpen = 1.22f; }
    if (a.stun > 0) { p.head.z += .28f * std::sin(t * 14); p.chest.x -= .15f; }
    if (a.ko > .01f) p = blend(p, koPose(t), a.ko);
    p.hips.y -= a.land * .13f; p.legU[0].x -= a.land * .5f; p.legU[1].x -= a.land * .5f; p.legF[0].x += a.land * .9f; p.legF[1].x += a.land * .9f; p.chest.x += a.land * .22f;

    float S = a.scale, sq = 1 - a.land * .06f; Xf root = xfYaw(yaw, a.pos).scaled({S * (1 + a.land * .04f), S * sq, S * (1 + a.land * .04f)}); Color one{1, 1, 1, 1}; float F = a.flash, G = a.glow; auto D = [&](MeshId m, const Xf& x, Color c = {1, 1, 1, 1}) { r.draw(m, x, c, F, G); }; (void)one;
    Xf hips = root * xfEuler(p.hipsR.x, p.hipsR.y, p.hipsR.z, Vec3{0, HIP_Y, 0} + p.hips), chest = hips * xfEuler(p.chest.x, p.chest.y, p.chest.z, {0, .115f, .005f}), neck = chest * xfMove({0, .315f, .0f}), head = neck * xfEuler(p.head.x, p.head.y, p.head.z, {0, .055f, .012f}) * xfMove({0, .195f, .03f});
    D(s.hips, hips); D(belt, hips * xfMove({0, .035f, .005f})); D(s.chest, chest); D(s.head, head);

    // Face: blinks, happy arches when cheering, crosses when knocked out.
    bool dizzy = a.ko > .5f, happy = a.mood == Mood::CHEER || a.mood == Mood::SLEEP; float bl = fract(t * .27f) * 3.7f, lid = bl < .13f ? std::fabs(bl / .065f - 1) : 1; if (a.hurt > .2f) lid = .22f;
    if (dizzy) D(s.eyeDizzy, head); else if (happy) D(s.eyeHappy, head); else { float e = std::max(.07f, lid * eyeOpen * (a.swing >= 0 ? .80f : 1)); D(s.eye, head * xfMove({0, .018f * (1 - e), 0}).scaled({eyeOpen > 1 ? 1.12f : 1, e, 1})); }
    float tw = fract(t * .31f + .4f) > .93f ? std::sin(t * 50) * .16f : 0, earBack = a.run * .28f + a.hurt * .7f + a.slide * .3f + a.air * .15f - a.spook * .1f;
    D(s.earL, head * xfEuler(-.10f - earBack, .22f, -.26f - tw - a.wet * .5f, {.152f, .195f, -.005f})); D(s.earR, head * xfEuler(-.10f - earBack, -.22f, .26f + tw + a.wet * .5f, {-.152f, .195f, -.005f}));
    int hk = look.hat % HATS; if (hk) D(hat[hk], head * xfEuler(hk == 3 || hk == 2 ? -.14f : -.08f, 0, hk == 6 ? .16f : 0, {0, hk == 7 ? .125f : hk == 5 ? .135f : hk == 4 ? .20f : .205f, hk == 4 ? .02f : .01f}));

    // Legs: thigh, shin, and a paw that stays level with the floor.
    for (int i = 0; i < 2; i++) { float q = i ? -1.f : 1.f; Xf u = hips * xfEuler(p.legU[i].x, p.legU[i].y, p.legU[i].z, {q * .088f, -.065f, 0}), f = u * xfEuler(p.legF[i].x, 0, 0, {0, -.265f, 0}); D(s.legU, u); D(s.legF, f); float lvl = -(p.legU[i].x + p.legF[i].x + p.hipsR.x) * (1 - .55f * a.run * sat(p.legF[i].x - .3f)); if (a.ko > .5f) lvl = .3f; D(s.foot, f * xfEuler(clampf(lvl, -.9f, 1.1f), 0, 0, {0, -.232f, .004f})); }
    // Arms: two-bone reach toward the hand targets.
    Vec3 hand[2]; Xf inv = chest; for (int i = 0; i < 2; i++) {
        float q = i ? -1.f : 1.f; Vec3 sh{q * .158f, .225f, 0}, T = p.hand[i], d = T - sh; const float L1 = .235f, L2 = .205f; float l = clampf(length(d), .12f, (L1 + L2) * .985f); d = normalize(d) * l; Vec3 n = d / l; float ca = (L1 * L1 + l * l - L2 * L2) / (2 * L1 * l); Vec3 pole = normalize(Vec3{q * .75f, -.65f, -.45f}); pole = normalize(pole - n * dot(pole, n)); Vec3 el = sh + n * (L1 * ca) + pole * (L1 * std::sqrt(std::max(0.f, 1 - ca * ca))); Vec3 h = sh + d;
        auto limb = [&](Vec3 from, Vec3 to) { Vec3 y = normalize(from - to), z = normalize(Vec3{0, 0, 1} - y * y.z); if (std::fabs(y.z) > .97f) z = normalize(Vec3{0, 1, 0} - y * y.y); return Xf{cross(y, z), y, z, from}; };
        D(s.armU, inv * limb(sh, el)); D(s.armF, inv * limb(el, h)); hand[i] = inv.pt(h);
    }
    // Tail: a wave runs down the chain; fear makes it a bottle brush.
    Xf tl = hips * xfEuler(p.tailLift - .35f, 0, 0, {0, .02f, -.125f}); for (int i = 0; i < 9; i++) { float k = i / 8.f; float wag = std::sin(t * 2.4f * p.tailWag - i * .55f) * .13f * (1 + a.run * .3f); tl = tl * xfEuler(p.tailCurl * (i < 2 ? 1.f : i > 6 ? -.9f : .75f) + .05f * std::sin(t * 3 - i * .6f), wag, 0); float th = lerp(1, .74f, k) * puff; D(s.tail[i / 3], tl.scaled({th, th, 1})); tl = tl * xfMove({0, 0, -.132f}); }

    CatPoints o; o.head = head.t; o.neck = neck.t; o.chest = chest.pt({0, .15f, 0}); o.hand = hand[1]; Color sc = SCARF_COLORS[look.scarf % SCARVES]; D(scarf, neck * xfEuler(p.head.x * .3f, p.head.y * .3f, 0, {0, .015f, 0}), sc);
    if (a.sword) { Vec3 sd = normalize(chest.dir(p.sword)); if (a.ko > .3f) sd = normalize(root.dir(p.sword)); Vec3 side = cross(sd, {0, 1, 0}); if (length(side) < .1f) side = root.x; side = normalize(side); if (a.swing < 0 && a.spin <= 0) side = normalize(lerp(side, normalize(cross(sd, side)), .65f)); Xf w{normalize(cross(cross(sd, side), sd)), sd, {}, hand[1]}; w.z = cross(w.x, w.y); float gs = S * a.giant; if (a.ko > .3f) w.t = root.pt({-.55f, .08f, .2f}); r.draw(blade[look.blade % BLADES], w.scaled(gs), {1, 1, 1, 1}, F, G); o.swordBase = w.t + sd * (.25f * gs); o.swordTip = w.t + sd * (1.62f * gs); }
    // Scarf tails stream behind.
    if (tails) { Vec3 back = neck.pt({0, 0, -.16f}); for (int i = 0; i < 2; i++) { Vec3 wind = root.dir({(i ? -1.f : 1.f) * 3.2f, 2.f + 3 * std::sin(t * 5 + i * 2), -9.f - 5 * std::sin(t * 3.3f + i)}); tails[i].step(back, wind, .125f * S, dt); Xf b; for (int k = 0; k + 1 < Ribbon::N; k++) { Vec3 d = tails[i].p[k + 1] - tails[i].p[k]; float l = length(d); b = xfLook(d, tails[i].p[k], normalize(cross(root.x, normalize(d)) * -1.f)); D(ribbon, b.scaled({(.085f + k * .016f) * S, .11f * S, l}), sc * (i ? .92f : 1.f)); } } }
    return o;
}

void CatRig::portrait(Renderer& r, int cell, const Avatar& look) const {
    const Set& s = set[look.coat % COATS]; Xf h = xfEuler(.02f, .18f, .05f, {0, -.32f, 0}).scaled(2.5f); std::vector<std::pair<MeshId, Xf>> v{{s.head, h}, {s.eye, h}, {s.earL, h * xfEuler(-.10f, .22f, -.26f, {.152f, .195f, -.005f})}, {s.earR, h * xfEuler(-.10f, -.22f, .26f, {-.152f, .195f, -.005f})}};
    int hk = look.hat % HATS; if (hk) v.push_back({hat[hk], h * xfEuler(hk == 3 || hk == 2 ? -.14f : -.08f, 0, hk == 6 ? .16f : 0, {0, hk == 7 ? .125f : hk == 5 ? .135f : hk == 4 ? .20f : .205f, .01f})}); r.renderIcons(cell, v);
}
