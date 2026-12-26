// Headless checks: plays whole runs with a simple scripted cat and verifies the rules hold.
#include "../src/game/net.hpp"
#include <cstdio>
#include <cstdlib>
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { fails++; std::printf("FAIL %s:%d ", __FILE__, __LINE__); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)
static bool finite3(Vec3 v) { return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z); }

// Circles the crowd, dodges when something winds up nearby, grabs snacks.
static Input pilot(const Game& g, int i, Rng& r) {
    const Player& p = g.players[i]; Input in; Vec3 want; float th = 0;
    for (auto& e : g.enemies) { if (e.state == EState::DEAD) continue; Vec3 d = flat(p.pos - e.pos); float l = length(d) + .1f; if (l < 7 + e.radius) { float k = (e.state == EState::WINDUP || e.state == EState::ATTACK ? 2.6f : .8f) / l; want += d / l * k; want += Vec3{d.z, 0, -d.x} / l * k * .8f; th += k; } }
    float bd = 16; Vec3 snack; for (auto& u : g.pickups) { float l = distXZ(u.pos, p.pos); if (l < bd) bd = l, snack = u.pos; } for (auto& c : g.chests) { float l = distXZ(c.pos, p.pos); if (c.openT < 0 && l < 26 && l * .5f < bd) bd = l * .5f, snack = c.pos; }
    if (bd < 16) want += normalize(flat(snack - p.pos)) * .8f; else if (const Enemy* b = g.boss()) want += normalize(flat(b->pos - p.pos)) * .9f; else want += normalize(-flat(p.pos)) * .4f;
    float e = lengthXZ(p.pos); if (e > 48) want += -flat(p.pos) / e * 1.6f; want = normalize(want); in.move = {-want.x, want.z}; in.slide = th > 1 && r.chance(.1f); in.jump = r.chance(th > 1 ? .08f : .01f); in.special = true; return in;
}

static void run(Difficulty d, int cats, uint32_t seed) {
    static Game g; Avatar a[2]; g.start(Mode::ADVENTURE, cats, d, a, false, seed); Rng r(seed * 7 + 1); const float dt = 1 / 60.f; int maxE = 0, reached = 1; float t = 0; int lvlAt[8] = {};
    for (int n = 0; n < 60 * 60 * 14 && g.phase != Phase::WON && g.phase != Phase::LOST; n++) {
        Input in[2] = {pilot(g, 0, r), pilot(g, 1, r)}; while (g.choosing >= 0) g.choose(r.i((int)g.cards.size())); g.update(dt, in); t += dt; maxE = std::max(maxE, (int)g.enemies.size()); reached = std::max(reached, g.wave); if (g.wave < 8) lvlAt[g.wave] = g.level;
        for (int i = 0; i < cats; i++) { auto& p = g.players[i]; CHECK(finite3(p.pos) && finite3(p.vel), "player state blew up"); CHECK(lengthXZ(p.pos) < 62 && p.pos.y > -4 && p.pos.y < 40, "cat left the kingdom at %.1f %.1f %.1f", p.pos.x, p.pos.y, p.pos.z); CHECK(p.hp <= p.maxHp + .01f, "hp above max"); if (fails > 5) std::exit(1); }
        for (auto& e : g.enemies) if (!finite3(e.pos)) { CHECK(false, "enemy state blew up"); std::exit(1); }
        CHECK(g.pickups.size() <= 440 && g.shots.size() < 400, "object leak"); g.events.clear();
    }
    std::printf("difficulty %d cats %d seed %u: %s at wave %d after %.0fs, level %d (%d %d %d %d), kills %d, lives %d, max enemies %d, score %.0f\n", (int)d, cats, seed, g.phase == Phase::WON ? "WON" : g.phase == Phase::LOST ? "lost" : "timeout", reached, t, g.level, lvlAt[1], lvlAt[2], lvlAt[3], lvlAt[4], g.kills, g.players[0].lives, maxE, g.score);
    CHECK(g.phase == Phase::WON || g.phase == Phase::LOST, "run never ended");
}
static void duel(uint32_t seed) {
    static Game g; Avatar a[2]; g.start(Mode::DUEL, 2, Difficulty::COZY, a, true, seed); g.players[0].cpu = true; float t = 0; Input in[2];
    for (int n = 0; n < 60 * 60 * 10 && g.phase != Phase::MATCH_END; n++) { g.update(1 / 60.f, in); t += 1 / 60.f; g.events.clear(); for (int i = 0; i < 2; i++) CHECK(finite3(g.players[i].pos), "duel state blew up"); }
    std::printf("duel seed %u: %d-%d in %d rounds, %.0fs\n", seed, g.players[0].wins, g.players[1].wins, g.round, t); CHECK(g.phase == Phase::MATCH_END, "duel never ended"); CHECK(std::max(g.players[0].wins, g.players[1].wins) == 3, "bad score");
}
static void units() {
    Game g; Avatar a[2]; g.start(Mode::ADVENTURE, 1, Difficulty::NORMAL, a, false, 3); Input in[2]; const float dt = 1 / 60.f;
    CHECK(g.world.chestSpots.size() > 8, "chest spots missing"); for (auto& c : g.world.chestSpots) CHECK(g.world.river(c.x, c.z) > 3, "chest in the river");
    in[0].move = {0, 1}; Vec3 s = g.players[0].pos; for (int i = 0; i < 60; i++) g.update(dt, in); float run = distXZ(s, g.players[0].pos); CHECK(run > 6 && run < 9.5f, "run speed off: %.2f", run);
    in[0].jump = true; float top = 0, y0 = g.players[0].pos.y; for (int i = 0; i < 50; i++) { g.update(dt, in); top = std::max(top, g.players[0].pos.y - y0); } CHECK(top > 1.5f && top < 4, "jump height off: %.2f", top);
    g.players[0].invuln = 0; g.gainXp(1000); in[0] = {}; g.update(dt, in); CHECK(g.choosing == 0 && g.cards.size() == 3, "no level-up cards"); for (int i = 0; i < 3; i++) for (int j = i + 1; j < 3; j++) CHECK(g.cards[i].weapon != g.cards[j].weapon || g.cards[i].id != g.cards[j].id, "duplicate card"); int lv = g.level; g.choose(0); g.update(dt, in); CHECK(g.level == lv + 1, "levels skipped");
    Game h; h.start(Mode::ADVENTURE, 1, Difficulty::COZY, a, false, 5); h.skipToWave(5); for (int i = 0; i < 60 * 7; i++) h.update(dt, in); CHECK(h.phase == Phase::BOSS && h.boss(), "boss did not arrive"); h.players[0].invuln = 9; if (h.boss()) { h.hurtEnemy(h.enemies[0], 1e6f, {}, 0); h.update(dt, in); CHECK(h.phase == Phase::WON, "boss defeat ignored"); h.continueEndless(); CHECK(h.wave == 6, "endless did not start"); }
}
static void frameRates() { // the same inputs must cover the same ground at any refresh rate
    float dist[4], high[4], slide[4]; const float R[4] = {54, 60, 120, 240}; Avatar a[2];
    for (int k = 0; k < 4; k++) {
        Game g; g.start(Mode::DUEL, 2, Difficulty::COZY, a, false, 9); float dt = 1 / R[k]; Input in[2]; for (float t = 0; t < 2.6f; t += dt) g.update(dt, in); Player& p = g.players[0]; float y = p.pos.y; Vec3 s = p.pos;
        in[0].move = {1, 0}; for (float t = 0; t < 1; t += dt) g.update(dt, in); dist[k] = distXZ(s, p.pos); in[0].move = {}; in[0].jump = true; high[k] = 0; for (float t = 0; t < 1; t += dt) { g.update(dt, in); high[k] = std::max(high[k], p.pos.y - y); }
        in[0] = {}; for (float t = 0; t < 1; t += dt) g.update(dt, in); s = p.pos; in[0].move = {-1, 0}; in[0].slide = true; for (float t = 0; t < .8f; t += dt) g.update(dt, in); slide[k] = distXZ(s, p.pos);
    }
    for (int k = 1; k < 4; k++) { CHECK(std::fabs(dist[k] / dist[0] - 1) < .06f, "run distance at %.0f fps: %.2f vs %.2f", R[k], dist[k], dist[0]); CHECK(std::fabs(high[k] / high[0] - 1) < .08f, "jump height at %.0f fps: %.2f vs %.2f", R[k], high[k], high[0]); CHECK(std::fabs(slide[k] / slide[0] - 1) < .08f, "slide at %.0f fps: %.2f vs %.2f", R[k], slide[k], slide[0]); }
}
static void snapshots() { // online duels: state survives the trip and garbage is refused
    Game host, guest; Avatar a[2]; a[1].coat = 5; host.start(Mode::DUEL, 2, Difficulty::COZY, a, true, 4); host.players[0].cpu = true; guest.start(Mode::DUEL, 2, Difficulty::COZY, a, false, 1); Input in[2]; Rng r(8); size_t big = 0; int events = 0;
    for (int i = 0; i < 60 * 40; i++) { host.update(1 / 60.f, in); if (i % 2) continue; auto d = net::packState(host, host.events); big = std::max(big, d.size()); std::vector<Event> ev; CHECK(net::unpackState(guest, d, ev), "snapshot refused"); events += (int)ev.size(); host.events.clear(); CHECK(distXZ(guest.players[1].pos, host.players[1].pos) == 0 && guest.players[0].hp == host.players[0].hp && guest.phase == host.phase && guest.shots.size() == host.shots.size(), "snapshot differs");
        for (int k = 0; k < 4; k++) { auto bad = d; if (k == 0) bad.resize(r.i((int)d.size())); else if (k == 1) bad.push_back(7); else for (int q = 0; q < 6; q++) bad[r.i((int)bad.size())] = (uint8_t)r.i(256); Game g = guest; std::vector<Event> e2; bool ok = net::unpackState(g, bad, e2); if (k < 2) CHECK(!ok, "broken snapshot accepted"); if (ok) CHECK(finite3(g.players[0].pos) && g.shots.size() <= 60 && g.pickups.size() <= 20, "bad data got through"); } }
    CHECK(events > 50, "events lost"); CHECK(big < 9000, "snapshots too big: %zu", big); std::printf("largest snapshot %zu bytes, %d events\n", big, events);
}
int main(int argc, char** argv) {
    int part = argc > 1 ? std::atoi(argv[1]) : -1; // lets the runner split the work across cores
    if (part < 0 || part == 0) units(), frameRates(), snapshots();
    for (uint32_t s = 1; s <= 4; s++) if (part < 0 || part == (int)s) { run(Difficulty::COZY, 1, s); run(Difficulty::NORMAL, 1, s + 10); run(Difficulty::SPICY, 1, s + 20); run(Difficulty::COZY, 2, s + 30); duel(s); duel(s + 50); }
    std::printf(fails ? "%d checks failed\n" : "all checks passed\n", fails); return fails ? 1 : 0;
}
