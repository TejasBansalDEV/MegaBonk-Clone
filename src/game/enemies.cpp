// Everything cats are scared of, and the brains behind it.
#include "game.hpp"

void Game::hurtEnemy(Enemy& e, float dmg, Vec3 push, int by, bool canCrit) {
    if (e.state == EState::DEAD || (e.kind == Kind::BOSS && phase != Phase::BOSS)) return; Player& p = players[by];
    bool crit = canCrit && rng.chance(.05f + .08f * p.passive[P_BELL]); if (crit) dmg *= 2; if (e.nap > 0) dmg *= 1.4f;
    e.hp -= dmg; e.flash = 1; float heavy = e.kind == Kind::BOSS ? 0 : e.kind == Kind::UPRIGHT ? .12f : e.kind == Kind::PUG ? .6f : 1; if (e.elite) heavy *= .5f; e.knock += push * heavy;
    say(Ev::HIT, e.pos + Vec3{0, e.radius + .5f, 0}, dmg, crit); if (p.specialT <= 0) p.special = std::min(1.f, p.special + (e.kind == Kind::BOSS ? .0016f : .0022f));
    if (e.hp > 0) return;
    e.state = EState::DEAD; e.t = 0; e.nap = 0; kills++; chain++; chainT = 2.6f; bestChain = std::max(bestChain, chain); float mult = 1 + std::min(20, chain / 8) * .1f;
    static const int PTS[] = {25, 30, 60, 70, 60, 40, 900, 10000}; score += PTS[(int)e.kind] * mult * (e.elite ? 3 : 1); if (p.specialT <= 0) p.special = std::min(1.f, p.special + .022f);
    if (e.kind == Kind::BOSS) { say(Ev::BOSS_DOWN, e.pos); phase = Phase::WON; phaseT = 0; slowmo = 1.6f; for (auto& o : enemies) if (&o != &e && o.state != EState::DEAD) { o.state = EState::DEAD; o.t = 0; say(Ev::POP, o.pos, o.scale); } blasts.clear(); std::erase_if(shots, [](const Projectile& s) { return s.hostile; }); return; }
    say(Ev::KILL, e.pos, e.scale, (int)e.kind);
    if (e.kind == Kind::BALLOON) say(Ev::POP, e.pos, 1);
    if (e.kind == Kind::UPRIGHT) { for (int i = 0; i < 6; i++) drop(Item::XP_BIG, e.pos); drop(Item::MILK, e.pos); Chest c; c.pos = {e.pos.x, world.ground(e.pos), e.pos.z}; c.golden = true; c.yaw = yawFromDir(p.pos - e.pos); chests.push_back(c); }
    else { int n = e.elite ? 0 : e.kind == Kind::PUG || e.kind == Kind::WIZARD ? 2 : 1; for (int i = 0; i < n; i++) drop(Item::XP, e.pos); if (e.elite) { drop(Item::XP_BIG, e.pos); drop(Item::XP_BIG, e.pos); } if (rng.chance(.012f)) drop(Item::MILK, e.pos); else if (rng.chance(.012f)) { static const Item I[] = {Item::FRENZY, Item::GIANT, Item::MAGNET, Item::SHIELD, Item::NAP}; drop(I[rng.i(5)], e.pos); } }
}

static bool inLane(Vec3 p, Vec3 a, float yaw, float len, float half) { Vec3 d = p - a; float s = std::sin(yaw), c = std::cos(yaw), u = d.x * s + d.z * c, w = d.x * c - d.z * s; return u > -half && u < len && std::fabs(w) < half; }

void Game::updateEnemies(float dt) {
    for (size_t a = 0; a < enemies.size(); a++) for (size_t b = a + 1; b < enemies.size(); b++) { // gentle crowding
        Enemy &x = enemies[a], &y = enemies[b]; if (x.state == EState::DEAD || y.state == EState::DEAD || x.flying != y.flying) continue; float dx = y.pos.x - x.pos.x, dz = y.pos.z - x.pos.z, m = (x.radius + y.radius) * 1.02f, q = dx * dx + dz * dz;
        if (q >= m * m) continue; float l = std::sqrt(q) + 1e-3f, k = (m - l) / l * .35f, wx = y.radius / (x.radius + y.radius), wy = 1 - wx; if (x.state == EState::ATTACK) wx = 0; if (y.state == EState::ATTACK) wy = 0;
        x.pos.x -= dx * k * wx; x.pos.z -= dz * k * wx; y.pos.x += dx * k * wy; y.pos.z += dz * k * wy;
    }
    size_t total = enemies.size();
    for (size_t n = 0; n < total; n++) {
        if (enemies[n].kind == Kind::BOSS) { updateBoss(enemies[n], dt); continue; } // may spawn helpers, so take no references yet
        Enemy& e = enemies[n]; e.t += dt; e.flash = std::max(0.f, e.flash - dt * 7); e.hitCd -= dt; e.slow = std::max(0.f, e.slow - dt); e.phase += dt; e.cd -= dt; e.mouth = std::max(0.f, e.mouth - dt * 3);
        if (e.state == EState::DEAD) { e.pos += e.knock * dt; e.knock *= 1 - damp(4, dt); continue; }
        if (e.state == EState::SPAWN) {
            if (e.t > .55f) { e.state = EState::CHASE; e.t = 0;
                if (e.kind == Kind::CUCUMBER) for (int i = 0; i < count; i++) { Player& p = players[i]; Vec3 d = flat(e.pos - p.pos); if (length(d) < 5.5f && dot(normalize(d), dirFromYaw(p.yaw)) < .1f && p.spookCd <= 0 && p.grounded && !p.ko && p.specialT <= 0 && mode == Mode::ADVENTURE) { p.spookCd = 14; p.spookT = 0; p.vel = normalize(d) * -4; p.vel.y = 11.5f; p.grounded = false; p.sliding = false; p.invuln = .8f; say(Ev::SPOOK, p.pos, 0, i); break; } } }
            continue;
        }
        if (e.nap > 0) { e.nap -= dt; e.pos += e.knock * dt; e.knock *= 1 - damp(6, dt); if (e.flying) e.pos.y = lerp(e.pos.y, world.ground(e.pos) + .5f, damp(3, dt)); continue; }
        int ti = nearestPlayer(e.pos); Player& p = players[ti]; Vec3 d = flat(p.pos - e.pos); float l = length(d); Vec3 dir = l > .01f ? d / l : dirFromYaw(e.yaw); bool calm = p.ko || p.out || phase == Phase::LOST || phase == Phase::BREAK;
        float w = std::min(wave, 12), sp = 0, turn = 7; Vec3 mv = dir; float dmgK = 1 + .10f * (w - 1); if (e.elite) dmgK *= 1.4f;
        auto touch = [&](float dmg, float extra, float kick) { for (int i = 0; i < count; i++) if (distXZ(players[i].pos, e.pos) < e.radius + .45f + extra && std::fabs(players[i].pos.y - e.pos.y) < 1.5f + e.scale * .4f) hurtPlayer(i, dmg * dmgK, normalize(flat(players[i].pos - e.pos)) * kick + Vec3{0, 3, 0}); };
        auto go = [&](EState s) { e.state = s; e.t = 0; };
        switch (e.kind) {
        case Kind::DUSTBOT:
            if (e.state == EState::CHASE) { sp = 4.5f + w * .22f; if (!calm && l < 3.6f && e.cd <= 0) { go(EState::WINDUP); e.yaw = yawFromDir(dir); } }
            else if (e.state == EState::WINDUP) { e.mouth = 1; turn = 2; if (e.t > .5f) { go(EState::ATTACK); e.aim = dirFromYaw(e.yaw); } }
            else if (e.state == EState::ATTACK) { mv = e.aim; sp = 13; turn = 0; e.mouth = 1; touch(8, .1f, 7); if (e.t > .34f) { go(EState::RECOVER); e.cd = rng.range(1.3f, 2.4f); } }
            else if (e.t > .6f) go(EState::CHASE);
            break;
        case Kind::CUCUMBER: // hops along, then belly-flops
            if (e.state == EState::CHASE) { sp = std::fmod(e.phase, .62f) < .42f ? 6.6f : .6f; if (!calm && l < 5.5f && e.cd <= 0) { go(EState::WINDUP); e.aim = p.pos + flat(p.vel) * .25f; } }
            else if (e.state == EState::WINDUP) { if (e.t > .45f) { go(EState::ATTACK); e.vel = flat(e.aim - e.pos) / .55f; } }
            else if (e.state == EState::ATTACK) { e.pos += e.vel * dt; turn = 0; if (e.t > .55f) { touch(9, .75f, 7); say(Ev::STOMP, e.pos, .3f); go(EState::RECOVER); e.cd = rng.range(1.6f, 2.8f); } }
            else if (e.t > .8f) go(EState::CHASE);
            break;
        case Kind::PUG: // lowers the shield and charges down a marked lane
            if (e.state == EState::CHASE) { sp = 3.9f + w * .12f; if (!calm && l < 9 && l > 2 && e.cd <= 0) { go(EState::WINDUP); e.yaw = yawFromDir(dir); if (rng.chance(.35f)) say(Ev::BARK, e.pos, .6f); } else if (!calm && l < 1.5f && e.cd < 1) { touch(5, .1f, 5); } }
            else if (e.state == EState::WINDUP) { turn = e.t < .6f ? 4 : 0; if (e.t > .95f) { go(EState::ATTACK); e.aim = dirFromYaw(e.yaw); } }
            else if (e.state == EState::ATTACK) { mv = e.aim; sp = 16; turn = 0; touch(13, .15f, 11); if (e.t > .58f) { go(EState::RECOVER); e.cd = rng.range(2, 3.4f); } }
            else if (e.t > .9f) go(EState::CHASE);
            break;
        case Kind::WIZARD: // keeps away and squirts
            if (e.state == EState::CHASE) { float want = 9.5f; sp = 3.6f; mv = l > want + 1.5f ? dir : l < want - 2 ? -dir : Vec3{dir.z, 0, -dir.x} * (std::sin(e.phase * .7f) > 0 ? 1.f : -1.f); if (std::fabs(l - want) <= 2) sp = 1.8f; if (!calm && l < 14 && e.cd <= 0) { go(EState::WINDUP); e.shots = 0; } }
            else if (e.state == EState::WINDUP) { if (e.t > .8f) go(EState::ATTACK); }
            else if (e.state == EState::ATTACK) { int N = e.elite ? 5 : 3; if (e.t > e.shots * .2f && e.shots < N) { Vec3 c = e.pos + dirFromYaw(e.yaw) * .7f + Vec3{0, 1.05f * e.scale, 0}; float a = yawFromDir(p.pos - e.pos) + (e.shots - (N - 1) * .5f) * .13f; Projectile s{Shot::WATER, c, dirFromYaw(a) * 12.5f, c}; s.vel.y = clampf((p.pos.y + .8f - c.y) / std::max(.3f, l / 12.5f) + 2.5f * l / 12.5f, -6, 9); s.hostile = true; s.dmg = 8 * dmgK; s.radius = .3f; s.life = 2; shots.push_back(s); e.shots++; say(Ev::WHOOSH, c, .6f, 1); } if (e.t > N * .2f + .3f) { go(EState::RECOVER); e.cd = rng.range(2.4f, 3.8f); } }
            else if (e.t > .4f) go(EState::CHASE);
            break;
        case Kind::DRYER: // hovers in and blows a hot wind cone
            if (e.state == EState::CHASE) { sp = l > 4.2f ? 5.6f : 1; if (!calm && l < 5.6f && e.cd <= 0) { go(EState::WINDUP); } }
            else if (e.state == EState::WINDUP) { turn = 3; if (e.t > .7f) { go(EState::ATTACK); say(Ev::WHOOSH, e.pos, 1, 2); } }
            else if (e.state == EState::ATTACK) { turn = 1.1f; for (int i = 0; i < count; i++) { Player& q = players[i]; Vec3 v = flat(q.pos - e.pos); float m = length(v); if (m < 6.2f && std::fabs(wrapPi(yawFromDir(v) - e.yaw)) < .42f && q.specialT <= 0) { q.vel += normalize(v) * (46 * dt); if (std::fmod(e.t, .4f) < dt) hurtPlayer(i, 5 * dmgK, normalize(v) * 3); } } if (e.t > 1.3f) { go(EState::RECOVER); e.cd = rng.range(2, 3.2f); } }
            else if (e.t > .5f) go(EState::CHASE);
            break;
        case Kind::BALLOON: // drifts over and pops, which is rude
            if (e.state == EState::CHASE) { sp = 3.3f; if (!calm && l < 2.2f) { go(EState::WINDUP); } }
            else if (e.state == EState::WINDUP) { sp = .5f; if (e.t > .85f) { say(Ev::POP, e.pos, 1.6f); for (int i = 0; i < count; i++) if (distXZ(players[i].pos, e.pos) < 2.9f && std::fabs(players[i].pos.y - e.pos.y) < 2.6f) hurtPlayer(i, 12 * dmgK, normalize(flat(players[i].pos - e.pos)) * 9 + Vec3{0, 5, 0}); e.state = EState::DEAD; e.t = 0; } }
            break;
        case Kind::UPRIGHT: { // the hallway monster: sucks you in, then slams its handle
            if (e.state == EState::CHASE) { sp = 4.1f; if (!calm && l < 9 && e.cd <= 0) { e.step ^= 1; go(EState::WINDUP); e.shots = 0; say(Ev::ROAR, e.pos, .5f); } }
            else if (e.state == EState::WINDUP) { turn = 5; e.mouth = 1; if (e.t > .8f) { go(EState::ATTACK); e.aim = dirFromYaw(e.yaw); if (e.step) say(Ev::SUCK, e.pos, 2.2f); } }
            else if (e.state == EState::ATTACK) {
                e.mouth = 1; if (e.step) { turn = 1.6f; sp = 1; for (int i = 0; i < count; i++) { Player& q = players[i]; Vec3 v = flat(q.pos - e.pos); float m = length(v); if (m < 10 && std::fabs(wrapPi(yawFromDir(v) - e.yaw)) < .5f && q.specialT <= 0 && !q.ko) q.vel -= normalize(v) * ((q.sliding ? 14 : 34) * dt); } touch(14, .2f, 14); if (e.t > 2.2f) { go(EState::RECOVER); e.cd = 2; } }
                else { mv = e.aim; sp = 15; turn = 0; touch(16, .2f, 13); if (e.t > .75f) { go(EState::RECOVER); e.cd = 2.2f; say(Ev::STOMP, e.pos, .7f); } }
            } else if (e.t > 1.3f) go(EState::CHASE);
        } break;
        default: break;
        }
        if (e.slow > 0) sp *= .55f; if (calm && e.state == EState::CHASE) sp *= .3f; if (e.state == EState::RECOVER) sp = 0;
        if (turn > 0) e.yaw = lerpAngle(e.yaw, yawFromDir(dir), damp(turn, dt));
        if (!(e.kind == Kind::CUCUMBER && e.state == EState::ATTACK)) { Vec3 v = mv * sp; e.vel = lerp(e.vel, v, damp(e.state == EState::ATTACK ? 25 : 7, dt)); e.pos += flat(e.vel) * dt; }
        e.pos += e.knock * dt; e.knock *= 1 - damp(6, dt); if (!e.flying) world.collide(e.pos, e.radius * .8f); else if (lengthXZ(e.pos) > 60) e.pos = e.pos * (60 / lengthXZ(e.pos));
        float g = world.ground(e.pos); if (e.flying) g = std::max(g, World::WATER) + (e.kind == Kind::BALLOON ? 1.1f : 1.5f) + .2f * std::sin(e.phase * 2.2f);
        e.pos.y = lerp(e.pos.y, g, damp(e.flying ? 4 : 16, dt));
    }
    std::erase_if(enemies, [](const Enemy& e) { return e.state == EState::DEAD && e.t > (e.kind == Kind::BOSS ? 1e9f : .5f); });
}

// ---- Lord Vacuum, chauffeured by King Pug ----------------------------------
void Game::updateBoss(Enemy& b0, float dt) {
    size_t idx = &b0 - enemies.data(); auto B = [&]() -> Enemy& { return enemies[idx]; }; // spawning can move the vector
    { Enemy& b = B(); b.t += dt; b.flash = std::max(0.f, b.flash - dt * 7); b.phase += dt; b.cd -= dt; b.slow = 0; b.hitCd -= dt; }
    if (B().state == EState::DEAD) { B().mouth = lerp(B().mouth, 1, damp(2, dt)); return; }
    if (B().state == EState::SPAWN) { // rolls out of the castle gate during the intro
        Enemy& b = B(); float k = easeInOut(sat((phaseT - .6f) / 3.4f)); b.pos.z = lerp(56, 38, k); b.pos.x = 0; b.pos.y = world.ground(b.pos); b.vel = {0, 0, k > 0 && k < 1 ? -5.f : 0}; b.yaw = PI; b.mouth = phaseT > 4 && phaseT < 5.6f ? 1 : 0; if (phaseT > 4 && phaseT - dt <= 4) { say(Ev::ROAR, b.pos, 1.2f); say(Ev::BARK, b.pos, 1); } return;
    }
    Enemy& b = B(); int ti = nearestPlayer(b.pos); Player& p = players[ti]; Vec3 d = flat(p.pos - b.pos); float l = length(d); Vec3 dir = l > .01f ? d / l : dirFromYaw(b.yaw); bool calm = p.ko || p.out || phase == Phase::LOST;
    if (!b.rage && b.hp < b.maxHp * .5f) { b.rage = true; say(Ev::ROAR, b.pos, 1.4f); b.state = EState::RECOVER; b.t = 0; b.move = BossMove::NONE; b.cd = .4f; b.mouth = 1; for (int i = 0; i < count; i++) if (distXZ(players[i].pos, b.pos) < 8) players[i].vel += normalize(flat(players[i].pos - b.pos)) * 12; }
    float R = b.rage ? .78f : 1, sp = 0, turn = 0, mouth = 0; Vec3 mv = dir; auto go = [&](EState s) { b.state = s; b.t = 0; };
    auto touch = [&](float dmg, float extra, float kick) { for (int i = 0; i < count; i++) if (distXZ(players[i].pos, b.pos) < b.radius + .4f + extra && players[i].pos.y - b.pos.y < 2.4f) hurtPlayer(i, dmg, normalize(flat(players[i].pos - b.pos)) * kick + Vec3{0, 6, 0}); };
    if (b.state == EState::CHASE) {
        sp = b.rage ? 5.4f : 4.2f; turn = 2.6f; if (l < 4) sp = 0; touch(8, 0, 9);
        if (!calm && b.cd <= 0) { // never the same trick twice in a row
            BossMove m; do { m = (BossMove)(1 + rng.i(6)); } while (m == b.move || (m == BossMove::CALL && (int)enemies.size() > 12) || (m == BossMove::SUCK && l > 15) || (m == BossMove::SPIN && !b.rage));
            b.move = m; b.shots = 0; b.step = 0; go(EState::WINDUP); if (m == BossMove::CHARGE || m == BossMove::CALL) say(Ev::BARK, b.pos, 1);
        }
    } else if (b.state == EState::WINDUP) {
        float need = 1.f; if (b.move == BossMove::CHARGE) { need = 1.15f; turn = b.t < .75f * R ? 5 : 0; } else if (b.move == BossMove::SUCK) { need = .9f; turn = 3; mouth = 1; } else if (b.move == BossMove::BOMBS) { need = .6f; mouth = .8f; } else if (b.move == BossMove::STOMP) need = .8f; else if (b.move == BossMove::SPIN) need = 1.f; else need = .9f;
        if (b.t > need * R) { go(EState::ATTACK); b.aim = dirFromYaw(b.yaw); if (b.move == BossMove::SUCK) say(Ev::SUCK, b.pos, 3); if (b.move == BossMove::CHARGE) say(Ev::WHOOSH, b.pos, 1.4f, 3); }
    } else if (b.state == EState::ATTACK) {
        bool done = false;
        switch (b.move) {
        case BossMove::CHARGE: mv = b.aim; sp = 24; touch(20, .3f, 16); if (b.t > .85f) { b.step++; if (b.step < (b.rage ? 3 : 1) && !calm) { go(EState::WINDUP); b.t = .35f; } else done = true; say(Ev::STOMP, b.pos, 1); } break;
        case BossMove::SUCK:
            mouth = 1; turn = 1.5f; for (int i = 0; i < count; i++) { Player& q = players[i]; Vec3 v = flat(q.pos - b.pos); float m = length(v); if (m < 17 && m > .1f && std::fabs(wrapPi(yawFromDir(v) - b.yaw)) < .55f && !q.ko && q.specialT <= 0) { q.vel -= v / m * ((q.sliding ? 16.f : 40.f) * dt); if (m < b.radius + 1.1f) { hurtPlayer(i, 18, v / m * 19 + Vec3{0, 8, 0}); } } }
            if (b.t > 3) done = true; break;
        case BossMove::BOMBS: { int N = b.rage ? 10 : 6; mouth = .8f; turn = 2; if (b.shots < N && b.t > b.shots * .17f) { Player& q = players[rng.i(count)]; Vec3 to = b.shots % 3 == 0 ? q.pos + flat(q.vel) * .7f : world.randomSpot(rng, q.pos, 1.5f, 6.5f); Vec3 c = b.pos + dirFromYaw(b.yaw) * 1.5f + Vec3{0, 3, 0}; float T = 1.15f; Projectile s{Shot::DUSTBAG, c, flat(to - c) / T, c}; to.y = world.ground(to + Vec3{0, 3, 0}); s.vel.y = (to.y - c.y) / T + 11 * T; s.life = T + 1; s.hostile = true; s.dmg = 13; s.radius = 2.3f; shots.push_back(s); Blast w; w.pos = to; w.r = 2.3f; w.dur = T; w.dmg = 0; w.kind = 9; blasts.push_back(w); b.shots++; say(Ev::THROW, c, 1); } if (b.t > N * .17f + .9f) done = true; } break;
        case BossMove::STOMP: { int N = b.rage ? 4 : 3; if (b.shots < N && b.t > b.shots * .75f + .25f) { b.shots++; b.aim = b.pos; say(Ev::STOMP, b.pos, 1.3f, b.shots); touch(12, 1, 10); Projectile s{Shot::PURR, b.pos, {}, b.pos}; s.hostile = true; s.life = 1.5f; s.radius = 21; s.dmg = 14; shots.push_back(s); } if (b.t > N * .75f + .5f) done = true; } break;
        case BossMove::SPIN: mv = dir; sp = 9.5f; b.yaw = wrapPi(b.yaw + dt * 13); touch(15, .5f, 15); if (b.t > 3.2f) done = true; break;
        case BossMove::CALL: { int N = b.rage ? 7 : 5; Vec3 at = b.pos; float y = b.yaw; if (b.shots < N && b.t > b.shots * .14f) { b.shots++; Vec3 q = at + dirFromYaw(y + (b.shots - N * .5f) * .7f) * 5.5f; world.collide(q, 1); if (b.t > N * .14f) {} spawn(rng.chance(.75f) ? Kind::DUSTBOT : Kind::PUG, q); } Enemy& c = B(); if (c.t > N * .14f + .4f) { c.state = EState::RECOVER; c.t = 0; } return; }
        default: done = true;
        }
        if (done) go(EState::RECOVER);
    } else { mouth = b.rage && b.move == BossMove::NONE ? 1 : 0; if (b.t > (b.move == BossMove::NONE ? 1.4f : 1.5f * R)) { go(EState::CHASE); b.cd = (b.rage ? .7f : 1.4f); } }
    b.mouth = lerp(b.mouth, mouth, damp(9, dt)); if (turn > 0) b.yaw = lerpAngle(b.yaw, yawFromDir(dir), damp(turn, dt));
    b.vel = lerp(b.vel, mv * sp, damp(b.state == EState::ATTACK ? 14 : 5, dt)); b.pos += flat(b.vel) * dt; world.collide(b.pos, b.radius * .55f); b.pos.y = lerp(b.pos.y, world.ground(b.pos, .8f), damp(12, dt));
}
