// Developer tool: renders one model or pose at a time for eyeballing art changes.
#include "../src/art/foes.hpp"
#include "../src/art/scenery.hpp"
#include <emscripten.h>
#include <emscripten/html5.h>
#include <cstdio>
static Renderer R; static CatRig rig; static MeshId floorMesh; static FoeArt foes; static Scenery scn; static World W[2]; static Ribbon cape[3];
extern "C" EMSCRIPTEN_KEEPALIVE void shot(int kind, int coat, float t, float yaw, float dist, float h) {
    R.begin(); R.draw(floorMesh, Xf{}); View v; v.time = t; v.target = {0, h, 0}; v.eye = v.target + Vec3{std::sin(yaw) * dist, dist * .22f, std::cos(yaw) * dist}; v.fov = .6f; v.shadowRadius = 6; v.shadowCentre = {};
    auto cat = [&](Vec3 p, Avatar l, auto f) { CatAnim a; a.pos = p; a.time = t; f(a); Ribbon rb[2]; for (int i = 0; i < 60; i++) { Renderer dummy; (void)dummy; break; } for (int i = 0; i < 40; i++) for (int k = 0; k < 2; k++) rb[k].step(a.pos + Vec3{0, 1.05f, 0} - dirFromYaw(a.yaw) * .16f, dirFromYaw(a.yaw) * -9.f + Vec3{k ? -3.f : 3.f, 2, 0}, .125f, .016f); rig.draw(R, l, a, rb, 0); };
    Avatar l; l.coat = (uint8_t)coat;
    if (kind == 0) cat({}, l, [](CatAnim&) {});
    if (kind == 1) for (int i = 0; i < 8; i++) cat({(i - 3.5f) * -1.15f, 0, 0}, Avatar{(uint8_t)i, (uint8_t)i, (uint8_t)i, (uint8_t)(i % 6)}, [](CatAnim&) {});
    if (kind == 2) { int n = 0; auto x = [&] { return Vec3{(3.f - n++) * 1.75f, 0, 0}; };
        cat(x(), l, [&](CatAnim& a) { a.run = 1; a.stride = t * 9; a.yaw = 1.2f; }); cat(x(), l, [&](CatAnim& a) { a.air = 1; a.vy = 8; a.pos.y = .4f; a.yaw = .8f; }); cat(x(), l, [&](CatAnim& a) { a.slide = 1; a.yaw = 1.2f; }); cat(x(), l, [&](CatAnim& a) { a.swing = .4f; }); cat(x(), l, [&](CatAnim& a) { a.ko = 1; }); cat(x(), l, [&](CatAnim& a) { a.spook = 1; a.pos.y = .5f; }); cat(x(), l, [&](CatAnim& a) { a.mood = Mood::CHEER; }); }
    if (kind == 3) for (int i = 0; i < 7; i++) { Enemy e; e.kind = (Kind)i; e.state = coat == 1 ? EState::WINDUP : EState::CHASE; e.t = .35f; e.pos = {(i - 3) * -1.9f, i == 4 || i == 5 ? 1.f : 0.f, 0}; e.phase = t; e.yaw = 0; e.vel = {0, 0, 3}; e.mouth = coat; foes.draw(R, e, t); }
    if (kind == 4) { Enemy e; e.kind = Kind::BOSS; e.state = coat == 1 ? EState::ATTACK : EState::CHASE; e.move = coat == 1 ? BossMove::SUCK : BossMove::NONE; e.phase = 6; e.mouth = coat; e.t = 1; v.shadowRadius = 12; for (int i = 0; i < 40; i++) foes.drawBoss(R, e, t, cape, .016f, false); R.begin(); R.draw(floorMesh, Xf{}); foes.drawBoss(R, e, t, cape, .016f, false); cat({0, 0, 5.5f}, l, [](CatAnim& a) { a.yaw = PI; }); }
    if (kind == 5) { MeshId m[] = {foes.yarn, foes.fish, foes.hairball, foes.dustbag, foes.drop, foes.kitten, foes.xpFish, foes.xpBig, foes.milk, foes.bolt, foes.catnip, foes.bell, foes.shieldBell, foes.moon, foes.coin, foes.crystal, foes.heart, foes.star, foes.paw, foes.blanket, foes.coat, foes.spring, foes.claw, foes.stretch, foes.whisker, foes.chestBase, foes.chestLid}; int n = 0; for (MeshId q : m) { R.draw(q, xfYaw(yaw, {(n % 9 - 4) * -1.3f, .6f + n / 9 * 1.2f, 0})); n++; } }
    if (kind >= 6) { R.begin(); scn.draw(R, W[kind == 7], t, {}); l.coat = 0; Vec3 f = coat == 0 ? Vec3{0, 0, -10.5f} : coat == 1 ? Vec3{0, 0, 36} : coat == 2 ? Vec3{-4, 0, -30} : Vec3{0, 0, 0}; f.y = W[kind == 7].ground(f + Vec3{0, 4, 0}, 0); cat(f, l, [&](CatAnim& a) { a.run = 1; a.stride = t * 9; a.yaw = 0; }); v.target = f + Vec3{0, h, 0}; v.eye = v.target + Vec3{std::sin(yaw) * dist, dist * .33f, std::cos(yaw) * dist}; v.fov = 1.05f; v.shadowCentre = f + Vec3{0, 0, 14}; v.shadowRadius = 38; v.focus = f + Vec3{0, 1, 0}; v.focusFade = 1; R.setGround(W[kind == 7].groundMasks(512, 100), 512, 100); }
    R.renderScene(v); R.renderUi(); std::printf("tris %d calls %d\n", R.tris, R.drawCalls);
}
int main() {
    EmscriptenWebGLContextAttributes a; emscripten_webgl_init_context_attributes(&a); a.majorVersion = 2; a.antialias = false; a.alpha = false; a.preserveDrawingBuffer = true; auto c = emscripten_webgl_create_context("#canvas", &a); emscripten_webgl_make_context_current(c); std::printf("init %d\n", R.init());
    double t0 = emscripten_get_now(); rig.build(R); foes.build(R); W[0].build(World::KINGDOM); W[1].build(World::ARENA); scn.build(R, W[0], W[1]); std::printf("build ms %.0f\n", emscripten_get_now() - t0); MeshBuilder m; m.color(0x7fbf4f, 0, .03f); for (int i = -8; i < 8; i++) for (int j = -8; j < 8; j++) m.quad({i * 1.f, 0, j * 1.f + 1}, {i + 1.f, 0, j + 1.f}, {i + 1.f, 0, j * 1.f}, {i * 1.f, 0, j * 1.f}); floorMesh = R.add(m); R.upload(); int w, h; emscripten_get_canvas_element_size("#canvas", &w, &h); R.resize(w, h, 1, 4); EM_ASM({ window.ready = true; });
}
