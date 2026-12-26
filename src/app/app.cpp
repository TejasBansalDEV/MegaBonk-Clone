#include "app.hpp"
#include <cstdio>
#include <emscripten.h>
#include <emscripten/html5.h>

// ---- Start-up ------------------------------------------------------------------
void App::boot() { web::init(); loadSettings(); EmscriptenWebGLContextAttributes a; emscripten_webgl_init_context_attributes(&a); a.majorVersion = 2; a.antialias = a.alpha = false; a.powerPreference = EM_WEBGL_POWER_PREFERENCE_HIGH_PERFORMANCE; auto gl = emscripten_webgl_create_context("#canvas", &a); if (gl <= 0 || emscripten_webgl_make_context_current(gl) != EMSCRIPTEN_RESULT_SUCCESS || !r.init()) { EM_ASM({ const e = document.getElementById('note'); if (e) { e.textContent = 'This game needs WebGL 2. Please try a recent version of Chrome, Edge, Firefox or Safari.'; e.style.display = 'block'; } }); broken = true; return; } last = emscripten_get_now(); }
void App::load() { // one slice per frame so the progress bar can move
    int s = loadStep++;
    if (s == 1) { cats.build(r); foes.build(r); }
    if (s == 2) { worlds[0].build(World::KINGDOM); worlds[1].build(World::ARENA); }
    if (s == 3) { scenery.build(r, worlds[0], worlds[1]); fx.build(r, &foes, &cats); { MeshBuilder m(3); m.color(0x3d3a4a); m.push(xfEuler(PI / 2 - .5f, .7f, 0)); m.cyl({0, -.7f, 0}, .17f, .15f, 1.0f, 8); m.color(0xffd23f); m.cyl({0, .3f, 0}, .17f, .11f, .16f, 8); m.pop(); m.color(0xff3b30, .9f, 0); m.ball({.52f, .52f, .42f}, {.24f, .24f, .24f}, 1); laserIcon = r.add(m); } { MeshBuilder m(4); m.color(0xff8fc0, .1f, .03f); std::vector<Vec2> h; for (int i = 0; i < 20; i++) { float a = i * TAU / 20, q = std::sin(a); h.push_back({.42f * q * q * q, .034f * (13 * std::cos(a) - 5 * std::cos(2 * a) - 2 * std::cos(3 * a) - std::cos(4 * a))}); } m.extrude(h, .22f); m.color(0xffd3e6, .25f, .02f); for (int k = 0; k < 2; k++) for (int q : {-1, 1}) { std::vector<Vec3> arc; for (int i = 0; i <= 6; i++) { float a = (-.6f + i * .2f) * 1.0f; arc.push_back({q * std::cos(a) * (.68f + k * .24f), std::sin(a) * (.68f + k * .24f), 0}); } m.tube(arc, .055f, .055f, 5); } purrIcon = r.add(m); } r.upload(); }
    if (s == 4) { makeIcons(); }
    if (s >= 5 && s < 10) { int a = (s - 5) * S_TOTAL / 5, b = (s - 4) * S_TOTAL / 5; for (int i = a; i < b; i++) web::loadSound(i, renderSfx(i), AUDIO_RATE); }
    if (s >= 10 && s < 13) { Track k = s == 10 ? renderCozy() : s == 11 ? renderDrums() : renderBoss(); web::loadMusic(s - 10, k.l, k.r, AUDIO_RATE); }
    if (s == 13) { go(web::netInvited() ? Screen::ONLINE : Screen::TITLE); if (screen == Screen::ONLINE) { net = 2; web::netOpen(false); } }
}
void App::makeIcons() {
    auto I = [&](int c, MeshId m, float s, float rx = 0, float ry = 0, float rz = 0, Vec3 off = {}) { r.renderIcon(c, m, xfEuler(rx, ry, rz, off).scaled(s)); };
    I(IW + W_YARN, foes.yarn, 1.5f); I(IW + W_FISH, foes.fish, 1.35f, 0, 1.25f, .3f); I(IW + W_HAIRBALL, foes.hairball, 1.5f); I(IW + W_LASER, laserIcon, 1.02f, 0, 0, 0, {-.05f, -.05f, 0}); I(IW + W_CATNIP, foes.catnip, 1.25f, 0, 0, 0, {0, -.3f, 0}); I(IW + W_KITTENS, foes.kitten, 1.6f, 0, .4f); I(IW + W_PURR, purrIcon, .86f, 0, .45f);
    MeshId P[P_COUNT] = {foes.milk, foes.bolt, foes.claw, foes.bell, foes.whisker, foes.coat, foes.spring, foes.blanket, foes.moon, foes.stretch}; for (int i = 0; i < P_COUNT; i++) I(I_PASSIVE + i, P[i], 1.32f, 0, .45f);
    for (int i = 0; i < BLADES; i++) I(I_BLADE + i, cats.blade[i], 1.18f, 0, .45f, -.72f, {-.70f, -.68f, 0}); for (int i = 1; i < HATS; i++) I(I_HAT + i, cats.hat[i], i == 2 || i == 6 ? 2.7f : i == 3 ? 2.6f : 3.5f, .12f, .4f, 0, {0, i == 2 || i == 6 ? -.62f : i == 4 ? -.2f : -.38f, 0}); for (int i = 0; i < COATS; i++) cats.portrait(r, I_COAT + i, {(uint8_t)i, 0, 0, 0});
    I(I_HEART, foes.heart, 1.35f, 0, .45f); I(I_STAR, foes.star, 1.4f, 0, .45f); I(I_PAW, foes.paw, 1.25f, 0, .45f); I(I_FISH, foes.xpFish, 2.4f, 0, 1.25f); I(I_COIN, foes.coin, 1.4f, 0, .45f); r.renderIcons(I_CHEST, {{foes.chestBase, xfYaw(.2f, {0, -.62f, 0}).scaled(1.32f)}, {foes.chestLid, xfYaw(.2f, {0, -.62f, 0}).scaled(1.32f) * xfMove({0, .53f, -.37f})}}); I(I_CROWN, cats.hat[1], 3.7f, .05f, .4f, 0, {0, -.4f, 0}); I(I_BOT, foes.dustbot(0), 1.0f, 0, .3f, 0, {0, -.3f, 0}); faces();
}
void App::faces() { for (int i = 0; i < 2; i++) cats.portrait(r, I_FACE1 + i, screen == Screen::PLAY ? game.players[i].look : set.look[i]); for (int i = 0; i < 1; i++) r.renderIcon(IW + W_SWORD, cats.blade[set.look[0].blade % BLADES], xfEuler(0, .45f, -.72f, {-.70f, -.68f, 0}).scaled(1.18f)); }

void App::loadSettings() { std::string s = web::load(); int v[20] = {}, n = 0; const char* p = s.c_str(); while (*p && n < 20) { char* e; long x = std::strtol(p, &e, 10); if (e == p) break; v[n++] = (int)x; p = *e ? e + 1 : e; } if (n < 19 || v[0] != 1) return; set.music = sat(v[1] / 100.f); set.sound = sat(v[2] / 100.f); set.sens = sat(v[3] / 100.f); set.shake = v[4]; set.numbers = v[5]; set.quality = std::min(3, std::max(0, v[6])); set.best = std::max(0, v[7]); set.bestDuel = std::max(0, v[8]); set.seen = v[9]; set.diff = (Difficulty)(v[10] >= 0 && v[10] < 3 ? v[10] : 0); for (int i = 0; i < 2; i++) { int k = 11 + i * 4; auto m = [&](int x, int c) { return (uint8_t)(x >= 0 ? x % c : 0); }; set.look[i] = {m(v[k], COATS), m(v[k + 1], HATS), m(v[k + 2], SCARVES), m(v[k + 3], BLADES)}; } }
void App::saveSettings() { std::string s = "1"; auto a = [&](int v) { s += "," + std::to_string(v); }; a((int)std::lround(set.music * 100)); a((int)std::lround(set.sound * 100)); a((int)std::lround(set.sens * 100)); a(set.shake); a(set.numbers); a(set.quality); a(set.best); a(set.bestDuel); a(set.seen); a((int)set.diff); for (auto& l : set.look) { a(l.coat); a(l.hat); a(l.scarf); a(l.blade); } web::save(s); }

void App::go(Screen s) { screen = s; screenT = 0; paused = false; camSnap = true; if (s != Screen::PLAY) { web::lockPointer(false); faces(); } }
void App::startGame(Mode m, int n, bool cpu) {
    players = n; vsCpu = cpu; Avatar l[2] = {set.look[0], set.look[1]}; if (cpu) { l[1] = {(uint8_t)((l[0].coat + 1 + rng.i(COATS - 1)) % COATS), (uint8_t)rng.i(HATS), (uint8_t)((l[0].scarf + 1 + rng.i(SCARVES - 1)) % SCARVES), (uint8_t)rng.i(BLADES)}; } if (net == 1) l[1] = remoteLook; if (net == 2) { l[1] = set.look[0]; l[0] = remoteLook; }
    if (l[1].scarf == l[0].scarf) l[1].scarf = (uint8_t)((l[1].scarf + 1) % SCARVES); // tell the two apart
    game.world = worlds[m == Mode::DUEL]; game.start(m, n, set.diff, l, cpu, (uint32_t)emscripten_get_now() * 7919u + 17); fx.reset(); go(Screen::PLAY); faces(); for (auto& s : ease) s = {}; for (auto& a : tails) for (auto& b : a) b.ready = false; for (auto& c : cape) c.ready = false; camYaw = 0; camPitch = .36f; hpGhost[0] = hpGhost[1] = bossGhost = 1; bannerT = 9; newBest = false; endT = 0; tut = m == Mode::ADVENTURE && n == 1 && !set.seen ? 0 : 99; tutT = tutDone = slidTime = movedTime = 0; netErr[0] = netErr[1] = {}; netEvents.clear(); netQuiet = 0; stickFinger = -1; if (m == Mode::ADVENTURE && n == 1) { web::lockPointer(true); lockAsk = .001f; lockHint = 0; }
}
void App::restart() { if (net) { if (net == 1) startGame(Mode::DUEL, 2, false); return; } startGame(game.mode, players, vsCpu); }
void App::quitToTitle() { if (net) { web::netClose(); net = 0; netReady = false; } saveSettings(); go(Screen::TITLE); }

// ---- Frame -----------------------------------------------------------------------
void App::sizeCanvas() {
    Vec2 w = web::windowSize(); float pr = std::min(web::pixelRatio(), 2.f);
#ifdef MEOW_DEV
    if (devSize) pr = 1;
#endif
    int W = std::max(64, (int)(w.x * pr)), H = std::max(64, (int)(w.y * pr)); static const float S[] = {1, .8f, .62f, .5f}; static const int M[] = {4, 4, 2, 0}; static int was = -1; if (W != fw || H != fh || was != level) { fw = W; fh = H; was = level; web::setCanvas(W, H); r.resize(W, H, S[level] * (pr > 1.5f && level ? .8f : 1), M[level]); }
    r.uiScale = std::min(W / 1100.f, H / 600.f); if (w.y < 470) r.uiScale = std::min(W / 960.f, H / 520.f); r.uiW = W / r.uiScale; r.uiH = H / r.uiScale;
}
void App::quality() { // drop resolution a notch when the machine struggles, never flip back and forth
    if (set.quality) { level = set.quality == 1 ? 0 : set.quality == 2 ? 1 : 3; return; } avgMs = lerp(avgMs, std::min(dt * 1000, 100.f), .04f); if (screen == Screen::LOADING || screenT < 1.5f) { avgMs = std::min(avgMs, 17.f); return; } slowFrames = avgMs > 24 ? slowFrames + 1 : 0; if (slowFrames > 70 && level < 3) { level++; slowFrames = 0; avgMs = 16; }
}
bool App::mouseLook() const { return screen == Screen::PLAY && game.mode == Mode::ADVENTURE && game.count == 1; }

UiInput App::uiInput() {
    UiInput u; float k = (fw / web::windowSize().x) / r.uiScale; static Vec2 lastMouse; if (web::locked) { cursor = {clampf(cursor.x + web::mouseDelta.x * k, 0, r.uiW), clampf(cursor.y + web::mouseDelta.y * k, 0, r.uiH)}; u.useMouse = length(web::mouseDelta) > 0 || web::mouseHit; } else { u.useMouse = std::fabs(web::mouse.x - lastMouse.x) + std::fabs(web::mouse.y - lastMouse.y) > 0 || web::mouseHit; lastMouse = web::mouse; cursor = {web::mouse.x * k, web::mouse.y * k}; } u.mouse = cursor; u.press = web::mouseHit; u.held = web::mouseDown;
    int nx = web::hit("ArrowRight") || web::hit("KeyD") ? 1 : web::hit("ArrowLeft") || web::hit("KeyA") ? -1 : 0, ny = web::hit("ArrowDown") || web::hit("KeyS") ? 1 : web::hit("ArrowUp") || web::hit("KeyW") ? -1 : 0; bool acc = web::hit("Enter") || web::hit("NumpadEnter") || web::hit("Space"); Pad a = web::pad(0), b = web::pad(1); int px = a.navX ? a.navX : b.navX, py = a.navY ? a.navY : b.navY; bool pa = a.accept || b.accept; if (px || py) { navRepeat -= dt; if (!navHeld || navRepeat <= 0) { nx = px; ny = px ? 0 : py; navRepeat = navHeld ? .13f : .38f; } navHeld = true; } else navHeld = false; if (pa && !acceptHeld) acc = true; acceptHeld = pa; u.navX = nx; u.navY = nx ? 0 : ny; u.accept = acc; return u;
}
void App::touchControls() {
    touchIn = {}; if (!web::usedTouch) return; float k = (fw / web::windowSize().x) / r.uiScale; Vec2 J{r.uiW - 92, r.uiH - 92}, S{r.uiW - 208, r.uiH - 74}, E{r.uiW - 86, r.uiH - 214}, A{r.uiW - 196, r.uiH - 186}; bool duel = game.mode == Mode::DUEL; stick = {}; bool have = false;
    for (auto& f : web::fingers) { Vec2 p{f.pos.x * k, f.pos.y * k}, s{f.start.x * k, f.start.y * k}; if (f.fresh) { f.job = length(s - J) < 58 ? 4 : length(s - S) < 50 ? 5 : length(s - E) < 50 ? 6 : duel && length(s - A) < 52 ? 7 : s.x < r.uiW * .42f && s.y > 90 ? 1 : s.y > 70 ? 2 : 0; } if (f.job == 1) { stickAt = s; stick = (p - s) * (1 / 62.f); float l = length(stick); if (l > 1) stick = stick * (1 / l); have = true; touchIn.move = {stick.x, -stick.y}; } if (f.job == 4) touchIn.jump = true; if (f.job == 5) touchIn.slide = true; if (f.job == 6) touchIn.special = true; if (f.job == 7) touchIn.attack = true; } if (!have) stickAt = {110, r.uiH - 120};
    auto B = [&](Vec2 c, float R, const char* s, bool on, Color col) { r.rect(c.x - R, c.y - R, 2 * R, 2 * R, R, col.alpha(on ? .85f : .45f), col.alpha(on ? .85f : .45f), 3, rgb(INK, .7f)); ui.label(s, c.x, c.y - 11, 20, rgb(0xffffff), CENTER, 2.5f); }; B(stickAt, 62, "", false, rgb(0xffffff)); B(stickAt + stick * 62, 28, "", have, rgb(YELLOW)); B(J, 52, "Jump", touchIn.jump, rgb(TEAL)); B(S, 44, "Slide", touchIn.slide, rgb(PURPLE)); if (duel) B(A, 48, "Bonk", touchIn.attack, rgb(REDC)); B(E, 44, "Storm", touchIn.special || game.players[0].special >= 1, game.players[net == 2].special >= 1 ? rgb(0xffc02e) : rgb(0x6a6080));
}
void App::readInput(Input in[2]) {
    using web::down; int n = web::padCount(); auto ax = [](bool a, bool b) { return (a ? 1.f : 0.f) - (b ? 1.f : 0.f); }; bool one = game.count == 1 || vsCpu || net; Input &a = in[0], &b = in[1];
    a.move = {ax(down("KeyD"), down("KeyA")), ax(down("KeyW"), down("KeyS"))}; a.jump = down("Space"); a.slide = down("ShiftLeft") || down("KeyC"); a.special = down("KeyE"); a.attack = down("KeyF") || down("KeyJ") || (web::mouseDown && !web::usedTouch);
    if (one) { if (!a.move.x) a.move.x = ax(down("ArrowRight"), down("ArrowLeft")); if (!a.move.y) a.move.y = ax(down("ArrowUp"), down("ArrowDown")); a.slide |= down("ShiftRight"); a.attack |= down("Slash"); a.special |= down("Enter"); }
    else { b.move = {ax(down("ArrowRight"), down("ArrowLeft")), ax(down("ArrowUp"), down("ArrowDown"))}; b.jump = down("ShiftRight") || down("Numpad0"); b.slide = down("Period") || down("Numpad2"); b.attack = down("Slash") || down("Numpad1"); b.special = down("Enter") || down("Numpad3") || down("NumpadEnter"); }
    auto pad = [&](Input& i, int k) { Pad p = web::pad(k); if (!p.on) return; if (length(p.move) > length(i.move)) i.move = p.move; i.jump |= p.jump; i.slide |= p.slide; i.special |= p.special; i.attack |= p.attack; if (one) { camYaw -= p.look.x * dt * 3.1f; camPitch = clampf(camPitch + p.look.y * dt * 2, -.12f, 1.2f); if (length(p.look) > .1f) lookIdle = 0; } }; if (one) pad(a, 0); else if (n == 1) pad(b, 0); else if (n > 1) pad(a, 0), pad(b, 1);
    if (web::usedTouch) { if (length(touchIn.move) > .08f) a.move = touchIn.move; a.jump |= touchIn.jump; a.slide |= touchIn.slide; a.special |= touchIn.special; a.attack |= touchIn.attack; }
    a.camYaw = b.camYaw = mouseLook() ? camYaw : 0;
}

void App::step(const Input in[2]) {
    int n = std::max(1, (int)std::ceil(dt / .0185f)); for (int k = 0; k < n; k++) game.update(dt / n, in); // small steps keep fast slides honest on slow screens
}
void App::netStep(const Input& me) {
    int st = web::netState(); if (st == 3) { quitToTitle(); toast = "Your friend had to go. Good duel!"; toastT = 0; return; } std::vector<uint8_t> d; netT -= dt; netQuiet += dt; if (netQuiet > 9) { web::netClose(); quitToTitle(); toast = "Lost the connection to your friend."; toastT = 0; return; }
    if (net == 1) { net::Keys k; while (web::netReceive(d)) { netQuiet = 0; if (net::unpackMsg(d, k, 2)) { remote = k.in; if (!std::isfinite(remote.move.x + remote.move.y)) remote.move = {}; remote.camYaw = 0; } } Input in[2] = {me, remote}; step(in); for (auto& e : game.events) netEvents.push_back(e); if (netT <= 0) { netT = 1 / 32.f; web::netSend(net::packState(game, netEvents)); netEvents.clear(); } }
    else { if (netT <= 0) { netT = 1 / 40.f; net::Keys k; k.in = me; web::netSend(net::packMsg(k)); } Vec3 was[2] = {game.players[0].pos, game.players[1].pos}; bool got = false; for (int i = 0; i < 2; i++) { Player& p = game.players[i]; float s = game.slowmo > 0 ? .35f : 1; p.pos += p.vel * (dt * s); if (p.grounded) p.pos.y = game.world.ground(p.pos); p.stride += lengthXZ(p.vel) * dt; p.swingT += dt; p.landT += dt; p.hurtT += dt; was[i] = p.pos; } for (auto& s : game.shots) s.pos += s.vel * dt, s.t += dt; game.time += dt; game.phaseT += dt; while (web::netReceive(d)) { netQuiet = 0; if (net::unpackState(game, d, game.events)) got = true; } if (got) for (int i = 0; i < 2; i++) { Vec3 e = was[i] + netErr[i] - game.players[i].pos; netErr[i] = length(e) > 2.5f ? Vec3{} : e; } for (auto& e : netErr) e *= 1 - damp(12, dt); }
}

void App::frame() {
    if (broken) return; web::startFrame();
    double now = emscripten_get_now(); dt = (float)((now - last) / 1000); last = now; dt = clampf(dt, .001f, .05f);
#ifdef MEOW_DEV
    dt *= devSpeed;
#endif
    t += dt; screenT += dt; quality(); sizeCanvas();
    if (screen == Screen::LOADING) { r.begin(); View v; v.eye = {0, 2, -8}; v.target = {0, 3, 0}; if (loadStep > 13) return; ui.begin(r, {}, dt); r.rect(0, 0, r.uiW, r.uiH, 0, rgb(0x6fb8ee), rgb(0xd5f0f7)); logo(r.uiW / 2, r.uiH * .30f, 1); float w = 360, x = r.uiW / 2 - w / 2, y = r.uiH * .70f; ui.bar(x, y, w, 20, loadStep / 13.f, rgb(0xffe36a), rgb(0xffb928)); static const char* L[] = {"Waking up the cat…", "Fluffing the pillows…", "Planting trees…", "Hiding cucumbers…", "Teaching pugs to march…", "Tuning the purrs…"}; std::string s = L[std::min(5, loadStep / 2)]; size_t e = s.find("…"); if (e != std::string::npos) s = s.substr(0, e) + "..."; ui.label(s, r.uiW / 2, y + 34, 20, rgb(INK), CENTER); ui.end(); r.renderScene(v); r.renderUi(); load(); web::endFrame(); return; }

    if (net && web::netState() == 2 && !netReady) { std::vector<uint8_t> d; netT -= dt; if (netT <= 0) { netT = .2f; net::Hello h; h.look = set.look[0]; h.kind = 4; web::netSend(net::packMsg(h)); } net::Hello h; while (web::netReceive(d)) if (net::unpackMsg(d, h, 4)) { remoteLook = h.look; netReady = true; net::Hello m; m.look = set.look[0]; m.kind = 4; web::netSend(net::packMsg(m)); startGame(Mode::DUEL, 2, false); break; } }
    Input in[2]; View v; v.time = t; bool play = screen == Screen::PLAY; bool cards = play && game.choosing >= 0, over = play && (game.phase == Phase::LOST || game.phase == Phase::MATCH_END || (game.phase == Phase::WON && game.phaseT > 3.2f)), menu = paused || cards || over;
    Pad p0 = web::pad(0), p1 = web::pad(1); bool st = p0.start || p1.start, startHit = st && !startHeld; startHeld = st;
    if (play) {
        if (!menu) { bool drag = web::mouseDown && !web::locked && !web::usedTouch; lookIdle += dt; if (mouseLook()) { float s = .0011f + .0042f * set.sens; Vec2 m; if (web::locked || drag) m = web::mouseDelta; for (auto& f : web::fingers) if (f.job == 2) m = m + (f.pos - f.last) * 1.9f; if (length(m) > 0) { camYaw -= m.x * s; camPitch = clampf(camPitch + m.y * s * .8f, -.12f, 1.2f); lookIdle = 0; } camDist = clampf(camDist + web::wheel * .006f, 5.2f, 14); if (web::locked) lockAsk = 0, noLock = false, lockHint = 0; else { lockHint += dt; if (web::mouseHit && !web::usedTouch) { web::lockPointer(true); lockAsk = .001f; } else if (lockAsk > 0 && (lockAsk += dt) > .8f) noLock = true, lockHint = 0, lockAsk = 0; } } readInput(in); }
        static bool wasLocked = false; if (wasLocked && !web::locked && !menu && mouseLook()) paused = true; wasLocked = web::locked;
        if ((web::hit("Escape") || web::hit("KeyP") || startHit) && !over && !cards) { paused = !paused; screenT = 0; pauseTab = 0; if (paused) web::lockPointer(false); else if (mouseLook()) web::lockPointer(true); } if (web::blurred && !menu && !net) paused = true;
        if (web::hit("KeyM")) { set.sound = set.sound > 0 || set.music > 0 ? 0 : .8f; set.music = set.sound > 0 ? .7f : 0; saveSettings(); } if (web::down("KeyR") && !cards && !net) { restartHold += dt; if (restartHold > .8f) { restartHold = 0; restart(); } } else restartHold = 0;
        if ((!paused && !cards) || net) {
#ifdef MEOW_DEV
            if (pilot && !game.players[0].ko) { Vec3 to; float best = 1e9f; for (auto& e : game.enemies) if (e.state != EState::DEAD && distXZ(e.pos, game.players[0].pos) < best) best = distXZ(e.pos, game.players[0].pos), to = e.pos - game.players[0].pos; if (best < 1e8f) { float a = yawFromDir(to) - camYaw + (best < 3.2f ? 1.5f : 0); in[0].move = {-std::sin(a), std::cos(a)}; } in[0].special = true; }
#endif
            if (net) netStep(in[0]); else step(in); if (screen != Screen::PLAY) { web::endFrame(); return; } for (auto& e : game.events) { fx.onEvent(e, game); hear(e); } game.events.clear(); fx.numbers = set.numbers; fx.update(dt, game);
        } else for (auto& e : game.events) { fx.onEvent(e, game); hear(e); } if (paused || cards) game.events.clear();
        cardsT = cards ? cardsT + dt : 0; if (over) endT += dt; else endT = 0; if (over && endT < dt * 1.5f && game.mode == Mode::ADVENTURE && game.score > set.best) { set.best = (int)std::min(game.score, 2e9); newBest = true; saveSettings(); }
    } else fx.update(dt, game);
    r.begin(); if (play) { camera(v); drawWorld(v); } else drawMenuScene(v);
    ui.begin(r, uiInput(), dt); ui.screen(play ? (cards ? 100 + game.level * 4 + game.choosing + (game.chestCards ? 2 : 0) : paused ? 90 + pauseTab : over ? 95 : 50) : (int)screen); if (play && !menu) ui.in.press = web::mouseHit && !web::locked, ui.in.accept = false, ui.in.navX = ui.in.navY = 0;
    if (shownWorld != (play ? game.world.kind : World::KINGDOM)) { shownWorld = play ? game.world.kind : World::KINGDOM; r.setGround(worlds[shownWorld].groundMasks(512, 100), 512, 100); }
    if (play) { hud(); if (cards) cardsUi(); else if (paused) pauseUi(); else if (over) endUi(); }
    else switch (screen) { case Screen::TITLE: title(); break; case Screen::SETUP: setup(); break; case Screen::DUEL: duelSetup(); break; case Screen::AVATAR: avatar(); break; case Screen::SETTINGS: settings(false); break; case Screen::ONLINE: online(); break; default: break; }
    if (toastT < 4 && !play) { toastT += dt; float w = r.textWidth(FONT_BODY, toast, 21) + 50, a = 1 - smooth(3.4f, 4, toastT); r.uiAlpha = a; r.rect(r.uiW / 2 - w / 2, r.uiH - 55, w, 46, 23, rgb(INK, .92f), rgb(INK, .92f), 2.5f, rgb(0xffffff, .8f)); ui.label(toast, r.uiW / 2, r.uiH - 44, 21, rgb(0xffffff), CENTER); r.uiAlpha = 1; }
    if (play && !menu && web::locked) cursor = {r.uiW / 2, r.uiH - 66}; cursorUi(); ui.end(); if (ui.clicked) click(S_CLICK); else if (ui.hovered) click(S_HOVER); music(); r.renderScene(v); r.renderUi(); web::endFrame();
}

// ---- Cameras and scene ----------------------------------------------------------------
void App::camera(View& v) {
    Vec3 f = game.focus(); bool duel = game.mode == Mode::DUEL; if (net) f = (game.players[0].pos + netErr[0] + game.players[1].pos + netErr[1]) * .5f; const World& w = game.world; Vec3 at, eye; float k = 8;
    if (mouseLook()) {
        const Player& p = game.players[0]; if (!web::locked && lookIdle > 1.1f && lengthXZ(p.vel) > 2.5f && (!web::usedMouse || web::usedTouch || noLock)) camYaw += clampf(wrapPi(yawFromDir(p.vel) - camYaw), -1.2f, 1.2f) * damp(.9f, dt); // without a mouse the camera drifts in behind the cat
        at = p.pos + Vec3{0, 1.7f, 0}; Vec3 d{std::sin(camYaw) * std::cos(camPitch), -std::sin(camPitch), std::cos(camYaw) * std::cos(camPitch)}; const Enemy* b = game.boss(); float D = camDist + (b && game.phase == Phase::BOSS ? 2.2f : 0) + (p.specialT > 0 ? 1.4f : 0) + sat(lengthXZ(p.vel) / 20) * 1.2f; static float Ds = 8.6f; Ds = lerp(Ds, D, damp(3, dt)); eye = at - d * Ds; k = 15; fov = lerp(fov, 1.0f + .16f * sat((lengthXZ(p.vel) - 9) / 9), damp(5, dt));
    } else { float sep = game.count > 1 && !game.players[0].out && !game.players[1].out ? distXZ(game.players[0].pos, game.players[1].pos) : 0; if (duel) { f.y = std::max(f.y, -1.f); float D = clampf(9.5f + sep * .72f, 11, 25); at = f * .72f + Vec3{0, 1.2f, 0}; eye = at + Vec3{0, D * .60f, -D * .80f}; } else { float D = 12.5f + sep * .55f + (game.boss() ? 3 : 0); at = f + Vec3{0, 1.2f, 0}; eye = at + Vec3{0, D * .62f, -D * .80f}; } k = 5; fov = lerp(fov, .92f, damp(4, dt)); }
    if (game.phase == Phase::BOSS_INTRO) { const Enemy* b = game.boss(); if (b) { float q = game.phaseT, a = PI + .75f - q * .16f; Vec3 c = b->pos + Vec3{0, lerp(2.6f, 1.3f, easeInOut(q / 3.4f)), 0}; float D = lerp(17, 10.5f, easeInOut(q / 3.4f)); Vec3 e2 = c + Vec3{std::sin(a) * D, lerp(4.5f, 1.7f, easeInOut(q / 3.4f)), std::cos(a) * D}; float back = smooth(5.1f, 6.2f, q); at = lerp(c, at, back); eye = lerp(e2, eye, back); k = q < .1f ? 1e3f : 9; } }
    if (game.phase == Phase::WON && game.phaseT > 1.4f) { Player& p = game.players[0]; const Enemy* b = game.boss(); Vec3 c = p.pos + Vec3{0, 1.1f, 0}; float a = (b ? yawFromDir(p.pos - b->pos) : p.yaw) + .35f * std::sin(t * .22f); Vec3 o = dirFromYaw(a), side{-o.z, 0, o.x}; for (int i = 0; i < game.count; i++) game.players[i].yaw = lerpAngle(game.players[i].yaw, a, damp(4, dt)); at = c - side * (game.phaseT > 3 ? 1.7f : 0.f) + Vec3{0, .35f, 0}; eye = at + o * 5.8f + Vec3{0, 1.0f, 0}; k = 2.6f; } if (duel && (game.phase == Phase::ROUND_END || game.phase == Phase::MATCH_END) && game.roundWinner >= 0 && (game.phaseT > .5f || game.phase == Phase::MATCH_END)) { Vec3 c = game.players[game.roundWinner].pos + Vec3{0, game.phase == Phase::MATCH_END ? .5f : 1.1f, 0}; at = c; eye = c + Vec3{1.6f, 2.0f, -6.6f}; k = 3.2f; if (game.phase == Phase::MATCH_END) { Player& p = game.players[game.roundWinner]; p.yaw = lerpAngle(p.yaw, PI - .25f, damp(5, dt)); } }
    if (camSnap) k = 1e4f, camSnap = false; camAt = lerp(camAt, at, damp(k, dt)); camEye = lerp(camEye, eye, damp(k, dt)); Vec3 e = camEye; float h = w.terrain(e.x, e.z); if (w.kind == World::KINGDOM) { float lift = std::max(h, World::WATER) + .7f - e.y; if (lift > 0) e.y += lift; } float s = set.shake ? fx.shake * fx.shake * .55f : 0; if (s > 0) e += Vec3{noise2(t * 24, 3) * s, noise2(t * 24, 9) * s, noise2(t * 24, 15) * s} * 1.6f;
    v.eye = e; v.target = camAt; v.fov = fov * (r.uiW / r.uiH < 1.2f ? 1.25f : 1); v.focus = mouseLook() ? game.players[0].pos + Vec3{0, 1, 0} : f + Vec3{0, 1, 0}; v.focusFade = game.phase == Phase::BOSS_INTRO || game.phase == Phase::WON || game.phase == Phase::MATCH_END ? 0 : 1; Vec3 look = normalize(flat(camAt - e)); v.shadowRadius = duel ? 24 : 34; v.shadowCentre = duel ? Vec3{} : f + look * 13.f;
    if (duel) { v.look.fogNear = 90; v.look.fogFar = 260; v.look.skyTop = rgb(0x4a90e2); } if (game.phase == Phase::BOSS || game.phase == Phase::BOSS_INTRO) { static float m = 0; m = lerp(m, 1, damp(.8f, dt)); v.look.skyTop = mix(v.look.skyTop, rgb(0x5a4bb8), .75f * m); v.look.skyLow = mix(v.look.skyLow, rgb(0xf6b9c8), .7f * m); v.look.fog = mix(v.look.fog, rgb(0xd9a9cf), .6f * m); v.look.sun = mix(v.look.sun, rgb(0xffd0a8), .6f * m); }
    const Player& me = game.players[net == 2]; float low = game.count == 1 && !me.ko ? smooth(.35f, .1f, me.hp / me.maxHp) * .5f : 0; hurtFlash = std::max(0.f, hurtFlash - dt * 2.2f); v.hurt = std::max(hurtFlash, low * (.7f + .3f * std::sin(t * 6))); v.calm = paused || game.choosing >= 0 ? .45f : game.phase == Phase::LOST ? .7f : 0;
}
static Color TRAIL[BLADES] = {rgb(0xdff4ff), rgb(0x8fd8ff), rgb(0xd0a8ff), rgb(0xffd89a), rgb(0x9fe8c8), rgb(0xffe07a)};
void App::drawWorld(View& v) {
    float d = paused || game.choosing >= 0 ? 0 : dt; scenery.draw(r, game.world, t, fx.squash);
    for (auto& e : game.enemies) { if (e.kind == Kind::BOSS) foes.drawBoss(r, e, game.time, cape, d, game.phase == Phase::WON); else foes.draw(r, e, game.time); }
    for (int i = 0; i < game.count; i++) { Player& p = game.players[i]; if (p.out) continue; if (p.invuln > 0 && !p.ko && p.sinceHit > .1f && p.hurtT < 1.2f && std::fmod(t, .14f) < .05f) continue; Vec3 keep = p.pos; p.pos += netErr[i]; CatAnim a = CatRig::fromPlayer(game, p, i, ease[i], d); pts[i] = cats.draw(r, p.look, a, tails[i], d); p.pos = keep; if (d > 0) fx.trail(i, pts[i], (p.swingT > p.swingDur * .12f && p.swingT < p.swingDur * .95f) || p.specialT > 0, p.frenzyT > 0 ? rgb(0x8fffa0) : TRAIL[p.look.blade % BLADES]); }
    fx.draw(r, game, t);
}
void App::drawMenuScene(View& v) {
    const World& w = worlds[0]; scenery.draw(r, w, t, {}); auto put = [&](int i, Vec3 p, float yaw, Mood m, float mt) { p.y = w.ground(p + Vec3{0, 3, 0}, 0); CatAnim a; a.pos = p; a.yaw = yaw; a.time = t + i * 3.3f; a.id = i; a.mood = m; a.moodT = mt; cats.draw(r, set.look[i], a, tails[i], dt); return p; };
    bool av = screen == Screen::AVATAR, two = screen == Screen::DUEL || screen == Screen::ONLINE || (screen == Screen::SETUP && players == 2); Vec3 at, eye; float fv = .8f;
    if (av) { if (web::mouseDown && cursor.x < r.uiW * .45f) catSpin += web::mouseDelta.x * .012f; else catSpin *= 1 - damp(.6f, dt); Vec3 p = put(editing, {0, 0, -9.4f}, PI + .25f + .25f * std::sin(t * .5f) + catSpin, screenT < 1.0f ? Mood::CHEER : Mood::HERO, screenT); at = p + Vec3{-1.75f, .92f, 0}; eye = p + Vec3{-1.55f, 1.55f, -4.6f}; fv = .72f; }
    else if (two) { Vec3 a = put(0, {1.35f, 0, -9.2f}, PI - .55f, Mood::HERO, t), b = put(1, {-1.35f, 0, -9.2f}, PI + .55f, Mood::HERO, t + 1.7f); at = (a + b) * .5f + Vec3{-2.1f, 1.0f, 0}; eye = at + Vec3{.3f * std::sin(t * .25f) + .5f, .55f, -7.4f}; }
    else { Vec3 p = put(0, {2.9f, 0, -9.3f}, PI - .35f, Mood::HERO, t); at = Vec3{0, p.y + 2.5f, -7}; eye = Vec3{.8f * std::sin(t * .17f), p.y + 1.75f, -16.6f}; for (int i = 0; i < 5; i++) { Enemy e; e.kind = i == 2 ? Kind::PUG : i == 4 ? Kind::CUCUMBER : Kind::DUSTBOT; float u = std::fmod(t * 1.7f + i * 2.6f, 44.f) - 22; e.pos = {u, 0, -3.2f + .8f * std::sin(u * .4f + i)}; if (std::fabs(e.pos.x) < 3.3f) e.pos.z = std::min(e.pos.z, -3.6f); e.pos.y = w.terrain(e.pos.x, e.pos.z); e.yaw = PI / 2; e.vel = {1.7f, 0, 0}; e.state = EState::CHASE; e.phase = t * 1.4f + i; foes.draw(r, e, t); } }
    if (camSnap) camAt = at, camEye = eye, camSnap = false; camAt = lerp(camAt, at, damp(4, dt)); camEye = lerp(camEye, eye, damp(4, dt)); v.eye = camEye; v.target = camAt; v.fov = fv * (r.uiW / r.uiH < 1.2f ? 1.3f : 1); v.shadowCentre = {0, 0, 2}; v.shadowRadius = 26; if (screen == Screen::SETTINGS) v.calm = .6f;
}

// ---- Sound ------------------------------------------------------------------------------
void App::click(int id, float rate) { web::playSound(id, set.sound, rate, 0); }
void App::sfx(int id, Vec3 p, float vol, float rate) { if (t - sndT[id] < (id == S_HIT || id == S_XP ? .035f : .06f) && t > sndT[id]) return; sndT[id] = t; Vec3 d = p - camAt; float l = length(d); float g = set.sound * vol / (1 + l * l * .0045f); if (g < .015f) return; web::playSound(id, g, rate, clampf(dot(d, r.camRight) * .045f, -.8f, .8f)); }
void App::hear(const Event& e) {
    Vec3 p = e.pos; float v = rng.range(.93f, 1.08f);
    switch (e.type) {
    case Ev::SWING: sfx(S_SWING, p, .8f, v * (1 + .12f * (e.b & 3))); break; case Ev::HIT: sfx(e.b ? S_CRIT : S_HIT, p, e.b ? .8f : .62f, v); break; case Ev::KILL: sfx(S_KILL, p, .7f, v); break; case Ev::HURT: sfx(S_HURT, p, .9f, v); hurtFlash = std::max(hurtFlash, .75f); break;
    case Ev::JUMP: sfx(S_JUMP, p, .7f, e.a > 0 ? 1.25f * v : v); break; case Ev::LAND: sfx(S_LAND, p, .4f + .5f * e.a, v); break; case Ev::SLIDE: sfx(S_SLIDE, p, .8f, v); break;
    case Ev::XP: xpRun = t - xpRunT < .5f ? std::min(xpRun + 1, 14) : 0; xpRunT = t; { static const int N[] = {0, 2, 4, 7, 9, 12, 14, 16, 19, 21, 24, 24, 24, 24, 24}; sfx(S_XP, p, .55f, std::pow(2.f, N[xpRun] / 12.f) * .84f); } break;
    case Ev::HEAL: sfx(S_HEAL, p); break; case Ev::POWER: sfx(S_POWER, p); if (e.b == (int)Item::FRENZY) sfx(S_MEOW, p, .8f, 1.2f); break; case Ev::LEVELUP: sfx(S_LEVEL, camAt); duck = 1; break; case Ev::CHEST: sfx(S_CHEST, p); break; case Ev::SPECIAL: sfx(S_SPECIAL, p); break; case Ev::YARN: sfx(S_YARN, p, .6f, v); break; case Ev::FISH: sfx(S_FISH, p, .6f, v); break; case Ev::HORK: sfx(S_HORK, p, .7f, v); break; case Ev::PURR: sfx(S_PURR, p, .9f); break; case Ev::SPLASH: case Ev::WET: sfx(S_SPLASH, p, .6f, v); break; case Ev::BOUNCE: sfx(S_BOUNCE, p, .7f, v); break; case Ev::BOOM: sfx(S_BOOM, p, .8f, v); break; case Ev::POP: sfx(S_POP, p, .7f, v); break; case Ev::BARK: sfx(S_BARK, p, .7f, v); break; case Ev::ROAR: sfx(S_ROAR, p, .9f); break;
    case Ev::WAVE: sfx(S_WAVE, camAt, .9f); banner = game.wave == 5 ? "" : "Wave " + std::to_string(e.b); bannerSub = Game::waveName(e.b); bannerT = 0; break;
    case Ev::SPOOK: sfx(S_SPOOK, p, 1, v); break; case Ev::KO: sfx(S_KO, p); break; case Ev::REVIVE: sfx(S_REVIVE, p); break; case Ev::WIN: sfx(S_WIN, camAt, .9f); if (e.b == 1) { banner = "Wave clear!"; bannerSub = "Catch your breath"; bannerT = 0; } if (e.b == 2 && !net && !vsCpu) set.bestDuel++; break; case Ev::LOSE: sfx(S_LOSE, camAt); break;
    case Ev::WHOOSH: case Ev::THROW: sfx(S_WHOOSH, p, .6f, v); break; case Ev::STOMP: sfx(S_STOMP, p, .5f + .5f * e.a, v); break; case Ev::BLOCK: sfx(S_BLOCK, p); break; case Ev::COUNT: click(S_COUNT); banner = std::to_string(e.b); bannerSub = e.b == 3 ? "Round " + std::to_string(game.round) : ""; bannerT = 0; break; case Ev::GO: click(S_GO); banner = "POUNCE!"; bannerSub = ""; bannerT = 0; break; case Ev::SUCK: sfx(S_SUCK, p, .8f); break;
    case Ev::BOSS_DOWN: sfx(S_WIN, camAt); sfx(S_STOMP, p); banner = "VACUUM DEFEATED!"; bannerSub = "The kingdom is quiet again"; bannerT = -.6f; break; case Ev::PICKCARD: sfx(S_CARD, camAt); break; default: break;
    }
}
void App::music() {
    bool play = screen == Screen::PLAY, boss = play && game.mode == Mode::ADVENTURE && (game.phase == Phase::BOSS || (game.phase == Phase::BOSS_INTRO && game.phaseT > .8f)); bool fight = play && !boss && (game.phase == Phase::FIGHT || game.mode == Mode::DUEL); duck = std::max(0.f, duck - dt * .8f); float d = (paused || (play && game.choosing >= 0) ? .55f : 1) * (1 - .5f * duck) * (play && game.phase == Phase::BOSS_INTRO && game.phaseT < .8f ? .1f : 1); float want[3] = {boss ? 0.f : .55f, fight ? .5f : 0.f, boss ? .62f : 0.f}; for (int i = 0; i < 3; i++) { musicMix[i] = lerp(musicMix[i], want[i] * d, damp(2.2f, dt)); web::musicVolume(i, musicMix[i] * set.music); }
}
