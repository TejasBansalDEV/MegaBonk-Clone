#include "game.hpp"

const UpgradeInfo WEAPON_INFO[W_COUNT] = {
    {"Big Ol' Sword", "Swings by itself when trouble is near.", "Longer, harder swings"},
    {"Yarn Ball", "Bounces from vacuum to vacuum.", "More yarn, more bounces"},
    {"Flying Fish", "A tuna that always comes back.", "More fish, bigger slap"},
    {"Hairball", "Hork! Splats a whole crowd.", "Bigger, more often"},
    {"Laser Pointer", "The red dot finally fights for you.", "Hotter, wider dot"},
    {"Catnip Cloud", "A dreamy haze that slows and stings.", "Wider, stronger haze"},
    {"Ghost Kittens", "Spooky kittens circle around you.", "One more kitten"},
    {"Purr Quake", "A purr so deep it shoves everyone back.", "Louder purring"}};
const UpgradeInfo PASSIVE_INFO[P_COUNT] = {
    {"Warm Milk", "+20 max health and a full tummy.", ""}, {"Zoomies", "Run 8% faster.", ""}, {"Sharp Claws", "+15% damage.", ""}, {"Lucky Bell", "+8% chance of a double hit.", ""},
    {"Magnetic Whiskers", "Snacks fly to you from farther away.", ""}, {"Fluffy Coat", "Take 9% less damage.", ""}, {"Spring Toes", "One more jump in the air.", ""},
    {"Cozy Blanket", "Slowly heal all the time.", ""}, {"Midnight Energy", "Attack 10% more often.", ""}, {"Big Stretch", "+12% attack size.", ""}};

const char* Game::waveName(int w) {
    static const char* N[] = {"The First Hum", "Pug Patrol", "Bath Time", "Bad Hair Day", "Lord Vacuum"};
    return w >= 1 && w <= 5 ? N[w - 1] : "Endless Zoomies";
}
const Enemy* Game::boss() const { for (auto& e : enemies) if (e.kind == Kind::BOSS) return &e; return nullptr; }
float Game::damageOf(const Player& p) const { return (1 + .15f * p.passive[P_CLAWS]) * (p.frenzyT > 0 ? 1.3f : 1); }
float Game::hasteOf(const Player& p) const { return (1 + .10f * p.passive[P_MIDNIGHT]) * (p.frenzyT > 0 ? 1.6f : 1); }
float Game::areaOf(const Player& p) const { return 1 + .12f * p.passive[P_STRETCH]; }
float Game::speedOf(const Player& p) const { return 8.6f * (1 + .08f * p.passive[P_ZOOM]) * (p.frenzyT > 0 ? 1.35f : 1) * (p.specialT > 0 ? 1.15f : 1) * (p.wet ? .7f : 1) * (p.wetT > 0 ? .75f : 1); }
float Game::reachOf(const Player& p) const { return (mode == Mode::DUEL ? 2.7f : 3.3f + .22f * (p.weapon[W_SWORD] - 1)) * areaOf(p) * (p.giantT > 0 ? 1.65f : 1); }
float Game::pickupRadius(const Player& p) const { return 3.2f * (1 + .35f * p.passive[P_WHISKER]); }
Vec3 Game::focus() const {
    Vec3 s; int n = 0; for (int i = 0; i < count; i++) if (!players[i].out) s += players[i].pos, n++;
    return n ? s / (float)n : players[0].pos;
}
int Game::nearestPlayer(Vec3 p) const { int b = 0; float bd = 1e9f; for (int i = 0; i < count; i++) if (!players[i].ko && !players[i].out) { float d = distXZ(p, players[i].pos); if (d < bd) bd = d, b = i; } return b; }
int Game::nearestEnemy(Vec3 p, float range, const uint32_t* skip, int ns) const {
    int b = -1; float bd = range;
    for (size_t i = 0; i < enemies.size(); i++) { auto& e = enemies[i]; if (e.state == EState::DEAD || e.state == EState::SPAWN) continue; bool s = false; for (int k = 0; k < ns; k++) s |= skip[k] == e.id; if (s) continue; float d = distXZ(p, e.pos) - e.radius; if (d < bd) bd = d, b = (int)i; }
    return b;
}

void Game::start(Mode m, int n, Difficulty d, const Avatar looks[2], bool cpu, uint32_t seed) {
    World w = std::move(world); *this = Game(); world = std::move(w); rng = Rng(seed); mode = m; count = n; diff = d;
    World::Kind want = m == Mode::DUEL ? World::ARENA : World::KINGDOM; if (world.props.empty() || world.kind != want) world.build(want);
    for (int i = 0; i < 2; i++) {
        Player& p = players[i]; p.active = i < n; p.out = i >= n; p.look = looks[i]; p.cpu = cpu && i == 1; p.weapon[W_SWORD] = 1;
        p.lives = d == Difficulty::COZY ? 9 : d == Difficulty::NORMAL ? 3 : 1; p.pos = {(i - (n - 1) * .5f) * -2.2f, 0, -10.5f}; p.pos.y = world.ground(p.pos + Vec3{0, 3, 0}, 0);
    }
    if (m == Mode::DUEL) { resetRound(); return; }
    wave = 0; beginWave(1);
}
void Game::beginWave(int w) {
    wave = w; waveT = 0; waveLen = w > 5 ? 60 : 48 + w * 4.f; phaseT = 0; eliteDone = 0; spawnT = 1.2f; phase = w == 5 ? Phase::BOSS_INTRO : Phase::READY; say(Ev::WAVE, focus(), 0, w);
    std::vector<Vec3> s = world.chestSpots; int want = w == 1 ? 2 : 3; for (auto& c : chests) if (c.openT < 0) want--;
    for (int i = 0; i < want && !s.empty(); i++) { int k = rng.i((int)s.size()); Chest c; c.pos = s[k]; c.yaw = yawFromDir(-s[k]); bool used = false; for (auto& o : chests) used |= distXZ(o.pos, c.pos) < 1 && o.openT < 0; if (!used) chests.push_back(c); s.erase(s.begin() + k); }
    if (w == 5) {
        for (auto& e : enemies) if (e.kind != Kind::BOSS && e.state != EState::DEAD) { e.state = EState::DEAD; e.t = 0; say(Ev::POP, e.pos, e.scale); }
        Enemy& b = spawn(Kind::BOSS, {0, 0, 51}); b.yaw = PI; b.state = EState::SPAWN; b.t = 0;
    }
}
void Game::skipToWave(int w) { enemies.clear(); beginWave(w); }
void Game::continueEndless() { endless = true; beginWave(6); }

Enemy& Game::spawn(Kind k, Vec3 pos, bool elite) {
    struct S { float hp, r, scale; bool fly; }; static const S T[] = {{17, .72f, 1, false}, {13, .5f, 1, false}, {44, .62f, 1, false}, {30, .6f, 1, false}, {24, .6f, 1, true}, {7, .7f, 1, true}, {430, 1.15f, 1, false}, {7600, 3.1f, 1, false}};
    const S& s = T[(int)k]; Enemy e; e.kind = k; e.id = nextId++; e.elite = elite; e.flying = s.fly; e.radius = s.r; e.scale = s.scale * (elite && k != Kind::BOSS && k != Kind::UPRIGHT ? 1.45f : 1); e.radius *= e.scale;
    float grow = 1 + .30f * (wave - 1) + (wave > 5 ? .28f * (wave - 5) : 0); if (k == Kind::BOSS) grow = 1; if (k == Kind::UPRIGHT) grow = 1 + .25f * (wave - 2);
    float co = count > 1 ? 1.5f : 1, df = diff == Difficulty::COZY ? .8f : diff == Difficulty::SPICY ? 1.25f : 1; e.hp = e.maxHp = s.hp * grow * co * df * (elite && k != Kind::UPRIGHT && k != Kind::BOSS ? 4 : 1);
    e.pos = pos; e.pos.y = world.ground({pos.x, pos.y + 4, pos.z}, 0) + (s.fly ? 1.5f : 0); int t = nearestPlayer(e.pos); e.yaw = yawFromDir(players[t].pos - e.pos); e.phase = rng.range(0, TAU); e.cd = rng.range(.2f, 1.4f);
    enemies.push_back(e); if (k != Kind::BOSS) say(Ev::SPAWN, e.pos, e.scale, (int)k); return enemies.back();
}

void Game::director(float dt) {
    phaseT += dt;
    if (phase == Phase::READY) { if (phaseT > 1.6f) { phase = Phase::FIGHT; phaseT = 0; } return; }
    if (phase == Phase::BREAK) { for (int i = 0; i < count; i++) if (!players[i].out && !players[i].ko) players[i].hp = std::min(players[i].maxHp, players[i].hp + dt * 5); if (phaseT > 4.5f) beginWave(wave + 1); return; }
    if (phase == Phase::BOSS_INTRO) { if (phaseT > 6.2f) { phase = Phase::BOSS; phaseT = 0; for (auto& e : enemies) if (e.kind == Kind::BOSS) { e.state = EState::CHASE; e.t = 0; e.cd = 1.2f; } } return; }
    if (phase != Phase::FIGHT && phase != Phase::BOSS) return;
    if (phase == Phase::FIGHT) waveT += dt;
    int alive = 0; for (auto& e : enemies) alive += e.state != EState::DEAD && e.kind != Kind::BOSS;
    float prog = sat(waveT / waveLen); int w = std::min(wave, 6);
    float cap = phase == Phase::BOSS ? 11 : (19 + w * 11) * lerp(.55f, 1.25f, prog) * (count > 1 ? 1.35f : 1) * (diff == Difficulty::SPICY ? 1.2f : diff == Difficulty::NORMAL ? 1.12f : 1) + (wave > 5 ? (wave - 5) * 6 : 0);
    spawnT -= dt; bool closing = phase == Phase::FIGHT && waveT > waveLen - 3;
    if (spawnT <= 0 && alive < cap && !closing) {
        spawnT = phase == Phase::BOSS ? 4.2f : lerp(1.75f, .85f, prog) * (w >= 3 ? .85f : 1);
        Kind k = Kind::DUSTBOT; float r = rng.f();
        if (phase == Phase::BOSS) k = r < .6f ? Kind::DUSTBOT : r < .8f ? Kind::CUCUMBER : Kind::BALLOON;
        else if (w == 1) k = r < .74f || waveT < 12 ? Kind::DUSTBOT : Kind::CUCUMBER;
        else if (w == 2) k = r < .44f ? Kind::DUSTBOT : r < .62f ? Kind::CUCUMBER : Kind::PUG;
        else if (w == 3) k = r < .34f ? Kind::DUSTBOT : r < .48f ? Kind::CUCUMBER : r < .68f ? Kind::PUG : r < .9f ? Kind::WIZARD : Kind::BALLOON;
        else k = r < .28f ? Kind::DUSTBOT : r < .40f ? Kind::CUCUMBER : r < .56f ? Kind::PUG : r < .70f ? Kind::WIZARD : r < .87f ? Kind::DRYER : Kind::BALLOON;
        int pack = k == Kind::DUSTBOT ? 4 + rng.i(3) + w / 2 : k == Kind::CUCUMBER ? 2 + rng.i(3) : k == Kind::PUG ? 2 + rng.i(2) + (w > 3) : k == Kind::WIZARD ? 1 + rng.i(2) : 2 + rng.i(2);
        int who = rng.i(count); if (players[who].out) who = nearestPlayer(players[0].pos); const Player& p = players[who];
        // Cucumbers do what cucumbers do: turn up right behind you.
        bool sneak = k == Kind::CUCUMBER && rng.chance(.5f); Vec3 c = sneak ? p.pos - dirFromYaw(p.yaw) * 3.6f : world.randomSpot(rng, p.pos, 15, 23); if (sneak) pack = 1;
        for (int i = 0; i < pack; i++) { bool big = k != Kind::BALLOON && !sneak && wave >= 2 && rng.chance(.045f); Vec3 at = sneak ? c : world.randomSpot(rng, c, .4f, 3.2f); spawn(k, at, big); }
    }
    if (phase == Phase::FIGHT) {
        int elites = wave == 1 ? 0 : wave <= 3 ? 1 : 2;
        if (eliteDone < elites && waveT > waveLen * (.45f + .3f * eliteDone)) { eliteDone++; spawn(Kind::UPRIGHT, world.randomSpot(rng, focus(), 13, 18), true); say(Ev::ROAR, enemies.back().pos, .7f); }
        if (waveT >= waveLen) {
            for (auto& e : enemies) if (e.state != EState::DEAD && e.kind != Kind::UPRIGHT) { e.state = EState::DEAD; e.t = 0; say(Ev::POP, e.pos, e.scale); drop(Item::XP, e.pos); }
            phase = Phase::BREAK; phaseT = 0; score += 500 * wave; for (auto& p : pickups) if (p.kind <= Item::XP_BIG) p.homing = true, p.to = nearestPlayer(p.pos); say(Ev::WIN, focus(), 0, 1);
        }
        itemT -= dt; if (itemT <= 0) { itemT = rng.range(13, 19); static const Item I[] = {Item::MILK, Item::MILK, Item::FRENZY, Item::GIANT, Item::MAGNET, Item::NAP, Item::SHIELD}; drop(I[rng.i(7)], world.randomSpot(rng, focus(), 7, 15)); }
    }
}

void Game::update(float dt, const Input in0[2]) {
    if (choosing >= 0) return; Input in[2] = {in0[0], in0[1]};
    if (slowmo > 0) { slowmo -= dt; dt *= .35f; }
    time += dt;
    if (mode == Mode::DUEL) updateDuel(dt, in); else director(dt);
    bool frozen = mode == Mode::DUEL && phase == Phase::READY;
    for (int i = 0; i < count; i++) {
        Player& p = players[i]; Input use = in[i]; if (frozen || phase == Phase::BOSS_INTRO || phase == Phase::WON || phase == Phase::LOST || phase == Phase::MATCH_END) use = Input{{0, 0}, in[i].camYaw};
        movePlayer(i, use, dt); if (!p.out) { fight(i, use, dt); if (mode == Mode::ADVENTURE && !p.ko && phase != Phase::BOSS_INTRO && phase != Phase::WON && phase != Phase::LOST) weapons(i, dt); }
    }
    if (count == 2 && !players[0].out && !players[1].out) { // friends share one screen, so keep them near each other
        Vec3 d = flat(players[1].pos - players[0].pos); float l = length(d), M = 24; if (l > M && mode == Mode::ADVENTURE) { d = d / l * ((l - M) * .5f); for (int i = 0; i < 2; i++) { players[i].pos += i ? -d : d; } }
        d = flat(players[1].pos - players[0].pos); l = length(d); if (l < .8f && l > 1e-3f && std::fabs(players[0].pos.y - players[1].pos.y) < 1.4f) { d = d / l * ((.8f - l) * .5f); players[0].pos -= d; players[1].pos += d; }
    }
    for (auto& e : enemies) if (e.kind == Kind::BOSS || e.kind == Kind::UPRIGHT) for (int i = 0; i < count; i++) { // big vacuums are solid
        Player& p = players[i]; bool wreck = phase == Phase::WON && e.kind == Kind::BOSS; Vec3 d = flat(p.pos - e.pos); float l = length(d), R = e.radius + (wreck ? 2.4f : .2f); if (p.out || l > R || p.pos.y - e.pos.y > 2.6f || (e.kind == Kind::UPRIGHT && e.state == EState::DEAD)) continue;
        d = l > .05f ? d / l : dirFromYaw(e.yaw); p.pos += d * std::min(R - l, 11 * dt); world.collide(p.pos, .42f); if (p.grounded) p.pos.y = world.ground(p.pos + Vec3{0, .6f, 0});
    }
    updateEnemies(dt); updateShots(dt); updateBlasts(dt); updatePickups(dt);
    if (chainT > 0 && (chainT -= dt) <= 0) chain = 0;
    if (mode == Mode::ADVENTURE && phase != Phase::WON && phase != Phase::LOST) {
        if (pendingChest >= 0) { choosing = pendingChest; pendingChest = -1; dealCards(true); }
        else if (pendingLevels > 0 && phase != Phase::BOSS_INTRO) { pendingLevels--; level++; say(Ev::LEVELUP, focus(), 0, level); choosing = players[0].out ? 1 : 0; dealCards(false); }
    }
}

void Game::gainXp(float v) { xp += v; while (xp >= xpNeed) { xp -= xpNeed; pendingLevels++; int L = level + pendingLevels; xpNeed = 5 + L * 5.6f + L * L * .66f; } }

void Game::dealCards(bool chest) {
    chestCards = chest; cards.clear(); Player& p = players[choosing]; std::vector<Card> pool; int nw = 0, np = 0; for (int i = 0; i < W_COUNT; i++) nw += p.weapon[i] > 0; for (int i = 0; i < P_COUNT; i++) np += p.passive[i] > 0;
    for (int i = 0; i < W_COUNT; i++) if (p.weapon[i] < MAX_LEVEL && (p.weapon[i] || nw < 5)) { pool.push_back({true, i, p.weapon[i] + 1}); if (p.weapon[i] || nw < 3) pool.push_back({true, i, p.weapon[i] + 1}); }
    for (int i = 0; i < P_COUNT; i++) { int cap = i == P_SPRING ? 2 : MAX_LEVEL; if (p.passive[i] < cap && (p.passive[i] || np < 6)) pool.push_back({false, i, p.passive[i] + 1}); }
    while (cards.size() < 3 && !pool.empty()) { Card c = pool[rng.i((int)pool.size())]; cards.push_back(c); std::erase_if(pool, [&](const Card& o) { return o.weapon == c.weapon && o.id == c.id; }); }
    if (cards.empty()) { choosing = -1; for (auto& q : players) q.hp = std::min(q.maxHp, q.hp + 30); }
}
void Game::choose(int i) {
    if (choosing < 0 || i < 0 || i >= (int)cards.size()) return; Player& p = players[choosing]; Card c = cards[i];
    if (c.weapon) { p.weapon[c.id] = (uint8_t)c.level; p.weaponT[c.id] = .3f; } else { p.passive[c.id] = (uint8_t)c.level; if (c.id == P_MILK) { p.maxHp += 20; p.hp = p.maxHp; } }
    say(Ev::PICKCARD, p.pos, 0, c.weapon ? c.id : 100 + c.id);
    if (!chestCards && choosing == 0 && count > 1 && !players[1].out) { choosing = 1; dealCards(false); } else { choosing = -1; cards.clear(); for (int k = 0; k < count; k++) players[k].invuln = std::max(players[k].invuln, 1.f); }
}

// ---- Cats ------------------------------------------------------------------
void Game::movePlayer(int i, const Input& in, float dt) {
    Player& p = players[i]; if (p.out) return;
    auto tick = [&](float& t) { if (t > 0) t = std::max(0.f, t - dt); }; for (float* t : {&p.invuln, &p.slideCd, &p.jumpBuf, &p.coyote, &p.wetT, &p.spookCd, &p.stun, &p.frenzyT, &p.giantT, &p.magnetT}) tick(*t);
    p.hurtT += dt; p.landT += dt; p.spookT += dt; p.sinceHit += dt;
    if (p.ko) { p.koT += dt; p.vel.x *= 1 - damp(3, dt); p.vel.z *= 1 - damp(3, dt); }
    bool can = !p.ko && p.stun <= 0; Vec2 mv = can ? in.move : Vec2{}; float ml = length(mv); if (ml > 1) mv = mv * (1 / ml), ml = 1;
    Vec3 f = dirFromYaw(in.camYaw), r{-f.z, 0, f.x}; Vec3 want = f * mv.y + r * mv.x; float sp = speedOf(p); // camera right is -X when looking along +Z

    bool jumpEdge = in.jump && !p.jumpHeld; p.jumpHeld = in.jump; if (jumpEdge && can) p.jumpBuf = .14f;
    bool slideEdge = in.slide && !p.slideHeld; p.slideHeld = in.slide;
    float hs = lengthXZ(p.vel);
    if (can && slideEdge && p.slideCd <= 0) { // zoom! a slide always gives a little burst
        Vec3 d = ml > .1f ? normalize(want) : dirFromYaw(p.yaw); float b = std::max(hs, sp) + 5.2f; b = std::min(b, 21.f); p.vel.x = d.x * b; p.vel.z = d.z * b; p.sliding = true; p.slideT = 0; p.slideCd = .55f; p.invuln = std::max(p.invuln, .28f); say(Ev::SLIDE, p.pos, 0, i, d);
    }
    if (p.sliding) { p.slideT += dt; if ((!in.slide && p.slideT > .25f) || hs < 3.2f || !can) p.sliding = false; }

    if (p.grounded) {
        Vec3 sl = world.slope(p.pos.x, p.pos.z);
        if (p.sliding) { float fr = p.wet ? 2.2f : .62f; p.vel.x += sl.x * 26 * dt; p.vel.z += sl.z * 26 * dt; p.vel.x *= 1 - damp(fr, dt); p.vel.z *= 1 - damp(fr, dt); p.vel += want * (9 * dt); float n = lengthXZ(p.vel); if (n > 24) { p.vel.x *= 24 / n; p.vel.z *= 24 / n; } }
        else { float a = damp(hs > sp * 1.1f ? 4.5f : 13, dt); if (p.stun > 0 && !p.ko) a = damp(2.5f, dt); p.vel.x = lerp(p.vel.x, want.x * sp, a); p.vel.z = lerp(p.vel.z, want.z * sp, a); }
        p.coyote = .11f; p.jumpsLeft = 1 + p.passive[P_SPRING]; p.airT = 0;
    } else {
        float a = damp(hs > sp ? 1.3f : 5, dt); if (ml > .05f) { float keep = std::max(sp, hs * .985f); p.vel.x = lerp(p.vel.x, want.x * keep, a); p.vel.z = lerp(p.vel.z, want.z * keep, a); } else { p.vel.x *= 1 - damp(1.1f, dt); p.vel.z *= 1 - damp(1.1f, dt); }
        p.vel.y -= (p.vel.y > 0 && !in.jump ? 38 : 25) * dt; p.vel.y = std::max(p.vel.y, -32.f); p.airT += dt;
    }
    if (p.jumpBuf > 0 && can && (p.coyote > 0 || p.jumpsLeft > 0)) {
        bool air = p.coyote <= 0; if (air) p.jumpsLeft--; p.vel.y = air ? 9.6f : 10.2f; p.grounded = false; p.coyote = 0; p.jumpBuf = 0; p.airT = 0; say(Ev::JUMP, p.pos, air ? 1.f : 0.f, i);
        if (air && ml > .1f) { float k = std::max(hs, sp); p.vel.x = want.x * k; p.vel.z = want.z * k; }
    }
    // Integrate, then settle onto whatever is underneath.
    Vec3 np = p.pos + p.vel * dt; if (p.grounded) np.y = p.pos.y; world.collide(np, .42f); float g = world.ground(np); bool was = p.grounded;
    if (p.grounded) {
        bool launch = p.sliding && hs > 11 && p.groundVy > 2.2f && g < p.pos.y - .015f;
        if (launch) { p.grounded = false; p.vel.y = std::min(p.groundVy * 1.15f, 11.f); say(Ev::JUMP, p.pos, 0, i); }
        else if (g >= p.pos.y - .55f) { p.groundVy = lerp(p.groundVy, (g - p.pos.y) / std::max(dt, 1e-4f), .5f); np.y = g; p.vel.y = 0; }
        else { p.grounded = false; p.vel.y = 0; p.groundVy = 0; }
    } else if (np.y <= g && p.vel.y <= 0) { np.y = g; float hit = -p.vel.y; p.vel.y = 0; p.grounded = true; p.groundVy = 0; p.landT = 0; if (hit > 6) say(Ev::LAND, np, sat(hit / 20), i); }
    p.pos = np;
    for (auto& c : world.cushions) if (distXZ(p.pos, c.pos) < c.r && p.pos.y < c.pos.y + .75f && p.vel.y <= 0 && p.pos.y > c.pos.y - 1 && !p.ko) { p.vel.y = c.power; p.grounded = false; p.jumpsLeft = 1 + p.passive[P_SPRING]; p.airT = 0; say(Ev::BOUNCE, c.pos, c.power, i); }
    bool w = world.inWater(p.pos) && p.grounded; if (w && !p.wet) say(Ev::SPLASH, p.pos, 1); p.wet = w;

    hs = lengthXZ(p.vel); float ty = p.yaw; if (hs > .6f && (ml > .05f || p.sliding)) ty = yawFromDir(p.vel); else if (p.swingT < p.swingDur) ty = p.attackYaw;
    if (p.stun > 0 || p.ko) ty = p.yaw; float dy = wrapPi(ty - p.yaw); p.yaw = wrapPi(p.yaw + dy * damp(p.sliding ? 9 : 13, dt)); p.lean = lerp(p.lean, clampf(dy * hs * .09f, -.42f, .42f), damp(8, dt));
    p.stride += hs * dt * 1.02f; p.idleT = hs < .4f && was ? p.idleT + dt : 0;
    p.hp = std::min(p.maxHp, p.hp + (p.ko ? 0 : .7f * p.passive[P_BLANKET] * dt));

    if (p.ko && mode == Mode::ADVENTURE && phase != Phase::LOST) {
        bool friendNear = false; for (int k = 0; k < count; k++) if (k != i && !players[k].ko && !players[k].out && distXZ(players[k].pos, p.pos) < 2.4f) friendNear = true;
        if ((p.lives > 0 && p.koT > 1.9f) || (p.lives <= 0 && friendNear && p.koT > 3)) { p.ko = false; p.koT = 0; p.hp = p.maxHp * (p.lives > 0 ? .8f : .4f); p.invuln = 3; p.special = std::max(p.special, .5f); areaHit(p.pos, 7, 25, 16, i); say(Ev::REVIVE, p.pos, 0, i); }
        else if (p.lives <= 0) { bool any = false; for (int k = 0; k < count; k++) any |= players[k].active && !(players[k].ko && players[k].lives <= 0); if (!any && p.koT > 2.2f) { phase = Phase::LOST; phaseT = 0; say(Ev::LOSE, p.pos); } }
    }
}

void Game::hurtPlayer(int i, float dmg, Vec3 push) {
    Player& p = players[i]; if (p.invuln > 0 || p.ko || p.out || p.specialT > 0 || phase == Phase::WON || phase == Phase::BREAK) return;
    if (mode == Mode::ADVENTURE) dmg *= (diff == Difficulty::COZY ? .6f : diff == Difficulty::SPICY ? 1.45f : 1.15f) * (1 - .09f * p.passive[P_FLUFF]);
    if (p.shield > 0) { p.shield = 0; p.invuln = .8f; p.vel += push * .4f; say(Ev::BLOCK, p.pos, 0, i); return; }
    p.hp -= dmg; p.hurtT = 0; p.invuln = mode == Mode::DUEL ? .32f : .65f; p.vel.x += push.x; p.vel.z += push.z; if (push.y > 0) { p.vel.y = push.y; p.grounded = false; } p.sliding = false; say(Ev::HURT, p.pos, dmg, i);
    if (p.hp <= 0) knockOut(i);
}
void Game::knockOut(int i) {
    Player& p = players[i]; if (p.ko) return; p.hp = 0; p.ko = true; p.koT = 0; p.specialT = 0; p.swingT = 9; p.sliding = false; say(Ev::KO, p.pos, 0, i);
    if (mode == Mode::ADVENTURE) { p.lives--; slowmo = .5f; }
}

void Game::fight(int i, const Input& in, float dt) {
    Player& p = players[i]; p.swingT += dt; p.attackCd -= dt * hasteOf(p); bool duel = mode == Mode::DUEL; bool atkEdge = in.attack && !p.attackHeld; p.attackHeld = in.attack; if (p.ko || p.stun > 0) return;
    float reach = reachOf(p); Player* foe = duel && count > 1 ? &players[1 - i] : nullptr;
    if (p.specialT > 0) {
        p.specialT -= dt; p.orbit += dt * 9; float R = duel ? 3.4f : 6.2f * areaOf(p); p.sinceHit += dt;
        if (std::fmod(p.specialT, duel ? .28f : .16f) < dt) { if (duel) { if (distXZ(foe->pos, p.pos) < R && std::fabs(foe->pos.y - p.pos.y) < 2.4f) { Vec3 d = normalize(flat(foe->pos - p.pos)); foe->invuln = foe->specialT > 0 ? foe->invuln : 0; hurtPlayer(1 - i, 7, d * 7 + Vec3{0, 5, 0}); } } else areaHit(p.pos, R, 11 * damageOf(p) * (1 + .08f * level), 6, i); }
        return;
    }
    if (duel) p.special = std::min(1.f, p.special + dt * .018f);
    if (in.special && p.special >= 1 && phase != Phase::READY) { p.special = 0; p.specialT = duel ? 1.7f : 4.2f; p.swingT = 9; say(Ev::SPECIAL, p.pos, p.specialT, i); return; }

    bool go = duel ? atkEdge && p.attackCd <= 0 : false; float ty = p.yaw;
    if (!duel && p.attackCd <= 0 && phase != Phase::WON && phase != Phase::LOST) {
        int k = nearestEnemy(p.pos, reach * .92f); if (k >= 0 && std::fabs(enemies[k].pos.y - p.pos.y) < 3.4f) { go = true; ty = yawFromDir(enemies[k].pos - p.pos); } else if (in.attack) go = true;
    }
    if (duel && go && distXZ(foe->pos, p.pos) < reach + 1.4f) { float a = yawFromDir(foe->pos - p.pos); if (std::fabs(wrapPi(a - p.yaw)) < 1.6f) ty = a; } // gentle aim help
    if (go) { p.combo = p.swingT < .7f + p.swingDur ? (p.combo + 1) % 3 : 0; p.swingT = 0; p.swingDur = (duel ? .34f : .36f) / std::min(1.8f, hasteOf(p)); p.attackCd = duel ? .42f : .60f; p.swingHit = false; p.attackYaw = ty; say(Ev::SWING, p.pos, reach, i * 4 + p.combo); if (duel && p.grounded) { p.vel += dirFromYaw(ty) * 3.2f; } }
    if (!p.swingHit && p.swingT > p.swingDur * .38f) {
        p.swingHit = true; bool spin = p.combo == 2; float half = spin ? PI : 1.95f;
        if (duel) {
            Vec3 d = flat(foe->pos - p.pos); float l = length(d); if (l < reach + .4f && std::fabs(foe->pos.y - p.pos.y) < 1.9f && (l < .8f || std::fabs(wrapPi(yawFromDir(d) - p.attackYaw)) < half * .8f) && foe->invuln <= 0 && !foe->ko) {
                float miss = 1 - foe->hp / foe->maxHp, dmg = (spin ? 14 : 9) * (p.giantT > 0 ? 1.5f : 1) * (p.airT > .15f ? 1.2f : 1); Vec3 n = l > .01f ? d / l : dirFromYaw(p.yaw); bool blocked = foe->shield > 0;
                hurtPlayer(1 - i, dmg, n * ((spin ? 12.f : 7.f) + miss * 7) + Vec3{0, spin ? 7.f : 3.6f, 0}); if (!blocked) { foe->stun = spin ? .42f : .24f; p.special = std::min(1.f, p.special + .13f); say(Ev::HIT, foe->pos + Vec3{0, 1, 0}, dmg, spin); }
            }
        } else {
            float dmg = (13 + 5.f * (p.weapon[W_SWORD] - 1)) * damageOf(p) * (spin ? 1.35f : 1) * (p.giantT > 0 ? 1.8f : 1);
            for (auto& e : enemies) { if (e.state == EState::DEAD || e.state == EState::SPAWN) continue; Vec3 d = flat(e.pos - p.pos); float l = length(d); if (l > reach + e.radius || std::fabs(e.pos.y - p.pos.y) > 3.6f) continue; if (l > e.radius + .5f && std::fabs(wrapPi(yawFromDir(d) - p.attackYaw)) > half) continue; hurtEnemy(e, dmg, normalize(d) * (spin ? 11.f : 7.f), i); }
            if (p.weapon[W_SWORD] >= MAX_LEVEL && spin) { Projectile s{Shot::SHOCK, p.pos + Vec3{0, .8f, 0}, dirFromYaw(p.attackYaw) * 17, p.pos}; s.life = .75f; s.dmg = dmg * .7f; s.radius = 1.5f; s.owner = i; s.pierce = 99; shots.push_back(s); }
        }
    }
}

void Game::weapons(int i, float dt) {
    Player& p = players[i]; float D = damageOf(p), A = areaOf(p), H = hasteOf(p); p.orbit += dt * 2.6f; p.laserOn = std::max(0.f, p.laserOn - dt * 4);
    for (int w = 1; w < W_COUNT; w++) {
        int L = p.weapon[w]; if (!L) continue; p.weaponT[w] -= dt * H; bool due = p.weaponT[w] <= 0; Vec3 c = p.pos + Vec3{0, 1.1f, 0};
        switch (w) {
        case W_YARN: if (due) { int n = 1 + (L >= 3) + (L >= 5); uint32_t sk[3] = {}; bool any = false; for (int k = 0; k < n; k++) { int e = nearestEnemy(p.pos, 15, sk, k); if (e < 0) break; sk[k] = enemies[e].id; any = true; Projectile s{Shot::YARN, c, normalize(enemies[e].pos + Vec3{0, .5f, 0} - c) * 17, c}; s.dmg = (11 + 4 * L) * D; s.pierce = 2 + L; s.owner = i; s.radius = .55f * A; s.life = 3; shots.push_back(s); } p.weaponT[w] = any ? 1.7f : .3f; if (any) say(Ev::YARN, c); } break;
        case W_FISH: if (due) { int e = nearestEnemy(p.pos, 13); if (e < 0) { p.weaponT[w] = .3f; break; } int n = 1 + (L >= 2) + (L >= 4); Vec3 d = normalize(flat(enemies[e].pos - p.pos)); for (int k = 0; k < n; k++) { float a = yawFromDir(d) + (k - (n - 1) * .5f) * .5f; Projectile s{Shot::FISH, c, dirFromYaw(a) * 19, c}; s.dmg = (12 + 4 * L) * D; s.pierce = 99; s.owner = i; s.radius = (.8f + .08f * L) * A; s.life = 1.7f; shots.push_back(s); } p.weaponT[w] = 2.3f; say(Ev::FISH, c); } break;
        case W_HAIRBALL: if (due) { std::vector<int> near; for (size_t k = 0; k < enemies.size(); k++) if (enemies[k].state == EState::CHASE && distXZ(enemies[k].pos, p.pos) < 14) near.push_back((int)k); if (near.empty()) { p.weaponT[w] = .3f; break; } const Enemy& e = enemies[near[rng.i((int)near.size())]]; Projectile s{Shot::HAIRBALL, c, {}, c}; Vec3 to = e.pos + e.vel * .5f; float T = .8f; s.vel = flat(to - c) / T; s.vel.y = (to.y - c.y) / T + .5f * 22 * T; s.life = T + 1; s.dmg = (24 + 9 * L) * D; s.radius = (2.3f + .25f * L) * A; s.owner = i; shots.push_back(s); p.weaponT[w] = 2.9f - .22f * L; say(Ev::HORK, c); } break;
        case W_LASER: { int e = nearestEnemy(p.pos, 11 + L); if (e >= 0) { Vec3 to = enemies[e].pos + Vec3{0, .3f, 0}; if (p.laserOn <= 0) p.laser = p.pos; p.laser = lerp(p.laser, to, damp(7, dt)); p.laserOn = 1; if (due) { areaHit(p.laser, (.9f + .12f * L) * A, (3.2f + 1.5f * L) * D, .6f, i); p.weaponT[w] = .2f; } } } break;
        case W_CATNIP: if (due) { p.weaponT[w] = .45f; float R = (2.7f + .32f * L) * A; for (auto& e : enemies) if (e.state != EState::DEAD && e.state != EState::SPAWN && distXZ(e.pos, p.pos) < R + e.radius) { hurtEnemy(e, (2.4f + 1.3f * L) * D, {}, i, false); e.slow = .6f; } } break;
        case W_KITTENS: if (due) { p.weaponT[w] = .12f; int n = 1 + L; for (int k = 0; k < n; k++) { float a = p.orbit + k * TAU / n; Vec3 q = p.pos + Vec3{std::sin(a), 0, std::cos(a)} * (2.6f * A); for (auto& e : enemies) if (e.state != EState::DEAD && e.state != EState::SPAWN && e.hitCd <= 0 && distXZ(e.pos, q) < .8f + e.radius) { e.hitCd = .5f; hurtEnemy(e, (9 + 2.5f * L) * D, normalize(flat(e.pos - p.pos)) * 6, i); } } } break;
        case W_PURR: if (due) { p.weaponT[w] = 4.4f - .3f * L; Projectile s{Shot::PURR, p.pos, {}, p.pos}; s.life = .55f; s.radius = (5 + .55f * L) * A; s.dmg = (13 + 5 * L) * D; s.owner = i; s.pierce = 999; shots.push_back(s); say(Ev::PURR, p.pos, s.radius); } break;
        }
    }
}

void Game::areaHit(Vec3 p, float r, float dmg, float push, int by) { for (auto& e : enemies) if (e.state != EState::DEAD && e.state != EState::SPAWN && distXZ(e.pos, p) < r + e.radius) hurtEnemy(e, dmg, normalize(flat(e.pos - p)) * push, by); }

// ---- Projectiles, delayed blasts and things to pick up ---------------------
void Game::updateShots(float dt) {
    for (size_t n = 0; n < shots.size(); n++) {
        Projectile& s = shots[n]; s.t += dt; Vec3 old = s.pos; Player& ow = players[s.owner];
        auto seen = [&](uint32_t id) { for (auto x : s.last) if (x == id) return true; return false; }; auto mark = [&](uint32_t id) { for (int k = 5; k > 0; k--) s.last[k] = s.last[k - 1]; s.last[0] = id; };
        switch (s.kind) {
        case Shot::WATER: s.vel.y -= 5 * dt; break;
        case Shot::YARN: s.vel.y -= 9 * dt; break;
        case Shot::FISH: { float k = s.t / s.life; if (k > .38f) { Vec3 d = ow.pos + Vec3{0, 1, 0} - s.pos; float l = length(d); s.vel = lerp(s.vel, normalize(d) * 23, damp(7, dt)); if (l < 1.1f) s.life = 0; if (s.life > 0) s.life = std::max(s.life, s.t + .2f); if (s.t > 5) s.life = 0; } } break;
        case Shot::HAIRBALL: case Shot::DUSTBAG: s.vel.y -= 22 * dt; break;
        default: break;
        }
        s.pos += s.vel * dt; float g = world.ground(s.pos, .1f);
        if (s.kind == Shot::PURR) {
            s.pos = s.from; float R0 = s.radius * sat((s.t - dt) / s.life), R1 = s.radius * sat(s.t / s.life);
            if (s.hostile) { for (int k = 0; k < count; k++) { Player& p = players[k]; float d = distXZ(p.pos, s.pos); if (d >= R0 - .5f && d < R1 + .3f && d > 2 && p.pos.y - world.terrain(p.pos.x, p.pos.z) < .75f) hurtPlayer(k, s.dmg, normalize(flat(p.pos - s.pos)) * 8 + Vec3{0, 6, 0}); } }
            else for (auto& e : enemies) { if (e.state == EState::DEAD || e.state == EState::SPAWN) continue; float d = distXZ(e.pos, s.pos); if (d >= R0 && d < R1 + .01f) hurtEnemy(e, s.dmg, normalize(flat(e.pos - s.pos)) * 13, s.owner); }
        } else if (s.kind == Shot::HAIRBALL || s.kind == Shot::DUSTBAG) {
            if (s.pos.y <= g + .2f && s.vel.y < 0) { s.pos.y = g; s.life = 0; say(Ev::BOOM, s.pos, s.radius, s.kind == Shot::DUSTBAG); if (!s.hostile) areaHit(s.pos, s.radius, s.dmg, 8, s.owner); else for (int k = 0; k < count; k++) { Vec3 d = players[k].pos - s.pos; if (lengthXZ(d) < s.radius && std::fabs(d.y) < 2) hurtPlayer(k, s.dmg, normalize(flat(d)) * 8 + Vec3{0, 5, 0}); } }
        } else {
            if (s.pos.y < g + .3f && s.kind != Shot::SHOCK) { if (s.kind == Shot::YARN) { s.pos.y = g + .3f; s.vel.y = 4.5f; } else if (s.kind == Shot::FISH) s.pos.y = g + .5f; else { s.life = 0; say(Ev::SPLASH, s.pos, .3f); } }
            if (s.hostile) { for (int k = 0; k < count; k++) { Player& p = players[k]; if (!p.ko && !p.out && length(p.pos + Vec3{0, .8f, 0} - s.pos) < s.radius + .55f) { if (p.invuln <= 0 && p.specialT <= 0) p.wetT = 1.6f; hurtPlayer(k, s.dmg, normalize(flat(s.vel)) * 5); say(Ev::WET, s.pos); s.life = 0; } } }
            else if (mode == Mode::DUEL) { Player& f = players[1 - s.owner]; if (!f.ko && length(f.pos + Vec3{0, .8f, 0} - s.pos) < s.radius + .6f && f.invuln <= 0) { hurtPlayer(1 - s.owner, s.dmg, normalize(flat(s.vel)) * 9 + Vec3{0, 5, 0}); f.stun = .3f; s.life = 0; say(Ev::HIT, s.pos, s.dmg); } }
            else for (auto& e : enemies) {
                if (e.state == EState::DEAD || e.state == EState::SPAWN || seen(e.id) || std::fabs(e.pos.y + .6f * e.scale - s.pos.y) > 2.2f + e.radius) continue; if (distXZ(e.pos, s.pos) > s.radius + e.radius) continue;
                hurtEnemy(e, s.dmg, normalize(flat(s.vel)) * 5, s.owner); mark(e.id); if (--s.pierce <= 0) { s.life = 0; break; }
                if (s.kind == Shot::YARN) { int k = nearestEnemy(s.pos, 9, s.last, 6); if (k >= 0) { Vec3 d = enemies[k].pos + Vec3{0, .5f, 0} - s.pos; s.vel = normalize(d) * 17; s.vel.y += 1.5f; } else s.vel = Vec3{-s.vel.z, 3, s.vel.x} * .8f; say(Ev::BOUNCE, s.pos, 0, 9); break; }
            }
        }
        (void)old;
    }
    std::erase_if(shots, [](const Projectile& s) { return s.t >= s.life; });
}
void Game::updateBlasts(float dt) {
    for (auto& b : blasts) { b.t += dt; if (b.t >= b.dur && b.dmg > 0) { say(Ev::BOOM, b.pos, b.r, b.kind); for (int k = 0; k < count; k++) { Vec3 d = players[k].pos - b.pos; if (lengthXZ(d) < b.r && std::fabs(d.y) < 2.2f) hurtPlayer(k, b.dmg, normalize(flat(d)) * 9 + Vec3{0, 5, 0}); } } }
    std::erase_if(blasts, [](const Blast& b) { return b.t >= b.dur; });
}
void Game::drop(Item k, Vec3 p) { Pickup u; u.kind = k; u.pos = p + Vec3{0, .5f, 0}; u.vel = {rng.range(-2.4f, 2.4f), rng.range(4, 7), rng.range(-2.4f, 2.4f)}; if (pickups.size() < 420) pickups.push_back(u); else if (k == Item::XP) gainXp(1); }
void Game::give(int i, Item k, Vec3 at) {
    Player& p = players[i];
    switch (k) {
    case Item::XP: gainXp(1); score += 5; say(Ev::XP, at, 0, i); return;
    case Item::XP_BIG: gainXp(6); score += 30; say(Ev::XP, at, 1, i); return;
    case Item::COIN: score += 100; say(Ev::XP, at, 1, i); return;
    case Item::MILK: p.hp = std::min(p.maxHp, p.hp + (mode == Mode::DUEL ? 25 : 40)); say(Ev::HEAL, at, 0, i); return;
    case Item::FRENZY: p.frenzyT = mode == Mode::DUEL ? 6 : 9; break;
    case Item::GIANT: p.giantT = mode == Mode::DUEL ? 6 : 10; break;
    case Item::MAGNET: for (auto& u : pickups) if (u.kind <= Item::XP_BIG) u.homing = true, u.to = i; break;
    case Item::NAP: for (auto& e : enemies) if (e.kind != Kind::BOSS && e.state != EState::DEAD) { e.nap = 6; e.state = EState::CHASE; } break;
    case Item::SHIELD: p.shield = 1; break;
    case Item::YARNBALL: { Player& f = players[1 - i]; Vec3 c = p.pos + Vec3{0, 1.2f, 0}; Projectile s{Shot::YARN, c, normalize(f.pos + Vec3{0, .8f, 0} - c) * 18, c}; s.vel.y += 1.5f; s.dmg = 14; s.owner = i; s.radius = .6f; s.life = 2.2f; shots.push_back(s); say(Ev::THROW, c); } break;
    }
    say(Ev::POWER, at, 0, (int)k);
}
void Game::updatePickups(float dt) {
    for (size_t n = 0; n < pickups.size(); n++) {
        Pickup& u = pickups[n]; u.t += dt; bool small = u.kind <= Item::XP_BIG;
        if (!u.homing) {
            u.vel.y -= 22 * dt; u.pos += u.vel * dt; float g = world.ground(u.pos) + .45f; if (u.pos.y < g) { u.pos.y = g; u.vel = u.vel * .4f; u.vel.y = u.vel.y < -3 ? -u.vel.y * .4f : 0; }
            if (u.t > .4f) for (int i = 0; i < count; i++) { Player& p = players[i]; if (p.ko || p.out) continue; float d = length(p.pos + Vec3{0, .7f, 0} - u.pos); if (small && d < pickupRadius(p)) u.homing = true, u.to = i, u.vel = normalize(u.pos - p.pos) * 5 + Vec3{0, 4, 0}; else if (!small && d < 1.5f) { Item k = u.kind; Vec3 at = u.pos; u.gone = true; give(i, k, at); break; } }
        } else { Player& p = players[u.to]; Vec3 d = p.pos + Vec3{0, .8f, 0} - u.pos; float l = length(d); u.vel = lerp(u.vel, normalize(d) * (14 + u.t * 3), damp(9, dt)); u.pos += u.vel * dt; if (l < .8f || l < length(u.vel) * dt) { u.gone = true; give(u.to, u.kind, u.pos); } }
        if (n < pickups.size() && !small && pickups[n].t > 24) pickups[n].gone = true;
    }
    std::erase_if(pickups, [](const Pickup& u) { return u.gone; });
    for (auto& c : chests) {
        if (c.openT >= 0) { c.openT += dt; continue; }
        for (int i = 0; i < count; i++) if (!players[i].ko && !players[i].out && distXZ(players[i].pos, c.pos) < 1.7f && std::fabs(players[i].pos.y - c.pos.y) < 2 && pendingChest < 0) { c.openT = 0; pendingChest = i; score += 250; say(Ev::CHEST, c.pos, 0, i); for (int k = 0; k < 6; k++) drop(Item::XP, c.pos); break; }
    }
    std::erase_if(chests, [](const Chest& c) { return c.openT > 3; });
}

// ---- Cat duels -------------------------------------------------------------
void Game::resetRound() {
    shots.clear(); pickups.clear(); phase = Phase::READY; phaseT = 0; roundWinner = -1; itemT = 4;
    for (int i = 0; i < 2; i++) { Player& p = players[i]; Player q; q.active = p.active; q.cpu = p.cpu; q.look = p.look; q.wins = p.wins; q.special = std::min(p.special, .8f); q.weapon[W_SWORD] = 1; p = q; p.pos = {i ? -6.5f : 6.5f, 0, 0}; p.pos.y = world.ground(p.pos + Vec3{0, 1, 0}); p.yaw = i ? PI / 2 : -PI / 2; }
}
void Game::updateDuel(float dt, Input in[2]) {
    float was = phaseT; phaseT += dt;
    if (phase == Phase::READY) { for (int k = 0; k < 3; k++) if (was < .5f + k * .6f && phaseT >= .5f + k * .6f) say(Ev::COUNT, {}, 0, 3 - k); if (phaseT > 2.3f) { phase = Phase::FIGHT; phaseT = 0; say(Ev::GO, {}); } return; }
    if (phase == Phase::ROUND_END) { if (phaseT > 2.8f) { if (players[0].wins >= 3 || players[1].wins >= 3) { phase = Phase::MATCH_END; phaseT = 0; say(Ev::WIN, players[roundWinner].pos, 0, 2); } else { round++; resetRound(); } } return; }
    if (phase != Phase::FIGHT) return;
    for (int i = 0; i < 2; i++) {
        if (players[i].cpu) in[i] = bot(i, dt); Player& p = players[i], &f = players[1 - i];
        if (p.sliding && p.slideT < .5f && distXZ(p.pos, f.pos) < 1.3f && std::fabs(p.pos.y - f.pos.y) < 1 && f.invuln <= 0 && f.stun <= 0) { hurtPlayer(1 - i, 5, normalize(flat(p.vel)) * 5 + Vec3{0, 6.5f, 0}); f.stun = .5f; say(Ev::HIT, f.pos + Vec3{0, .4f, 0}, 5); }
        if (p.pos.y < -9 && !p.ko) knockOut(i);
    }
    itemT -= dt; if (itemT <= 0 && pickups.size() < 3) { itemT = rng.range(4.5f, 7); static const Item I[] = {Item::MILK, Item::YARNBALL, Item::FRENZY, Item::GIANT, Item::SHIELD, Item::YARNBALL}; Vec3 q = world.randomSpot(rng, {0, 0, 0}, 2, 12); drop(I[rng.i(6)], q + Vec3{0, 5, 0}); }
    if (players[0].ko || players[1].ko) { roundWinner = players[0].ko ? 1 : 0; players[roundWinner].wins++; phase = Phase::ROUND_END; phaseT = 0; slowmo = .7f; }
}
Input Game::bot(int i, float dt) {
    Player& p = players[i]; const Player& f = players[1 - i]; Input o; Vec3 d = flat(f.pos - p.pos); float l = length(d); p.botT -= dt;
    if (p.botT <= 0) { p.botT = rng.range(.35f, .9f); p.botA = rng.range(-.9f, .9f); float r = rng.f(); p.botPlan = r < .60f ? 0 : r < .82f ? 1 : 2; }
    Vec3 want = l > .01f ? d / l : Vec3{0, 0, 1}; const Pickup* best = nullptr; float bd = 7; for (auto& u : pickups) { float k = distXZ(u.pos, p.pos); if (k < bd) bd = k, best = &u; }
    if (best && (l > 4 || p.hp < 40)) want = normalize(flat(best->pos - p.pos)); else if (p.botPlan == 1 && l < 5) want = xfYaw(p.botA * 1.6f).dir(want); else if (p.botPlan == 2 && l < 4.2f) want = -want;
    if (f.specialT > 0 && l < 6) want = -d / std::max(l, .01f);
    float edge = lengthXZ(p.pos); if (edge > world.radius - 4.2f) { want = normalize(want - flat(p.pos) / edge * 1.7f); if (!p.grounded || edge > world.radius - 1.5f) want = -flat(p.pos) / edge; }
    o.camYaw = 0; o.move = {-want.x, want.z}; if (l < 1.4f && p.botPlan == 0) o.move = o.move * .3f; // camera right is -X at yaw 0
    o.attack = l < reachOf(p) + .3f && p.attackCd <= 0 && !p.attackHeld && rng.chance(.16f); o.jump = (l < 3 && rng.chance(.012f)) || (!p.grounded && p.pos.y < -.4f) || (p.jumpHeld && p.vel.y > 2); o.slide = p.slideHeld ? p.slideT < .35f : (l > 5 && l < 8 && p.botPlan == 0 && rng.chance(.03f)); o.special = p.special >= 1 && l < 3; return o;
}
