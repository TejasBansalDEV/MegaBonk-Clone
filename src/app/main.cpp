#include "app.hpp"
#include <emscripten.h>

static App* app;
int main() { app = new App(); app->boot(); emscripten_set_main_loop([] { app->frame(); }, 0, false); return 0; }

#ifdef MEOW_DEV // hooks for the browser tests; never part of the shipped page
struct Dev {
    static void wave(int w) { app->game.skipToWave(w); }
    static int state(int k) { Game& g = app->game; switch (k) { case 0: return (int)app->screen; case 1: return (int)g.phase; case 2: return g.wave; case 3: return g.kills; case 4: return g.choosing; case 5: return (int)g.enemies.size(); case 6: return app->r.tris; case 7: return app->r.drawCalls; case 8: return (int)(g.players[0].hp); case 9: return g.level; case 10: return app->paused; case 11: return app->net; case 12: return app->netReady; case 13: return (int)(g.players[0].pos.x * 100); case 14: return (int)(g.players[1].pos.x * 100); case 15: return (int)(g.score); case 16: return app->level; case 17: return (int)(app->avgMs * 100); case 18: return g.players[0].wins * 10 + g.players[1].wins; case 19: return (int)(g.players[1].hp); } return -1; }
    static void give(int w, int l) { if (w < 20) app->game.players[0].weapon[w] = (uint8_t)l; else app->game.players[0].passive[w - 20] = (uint8_t)l; }
    static void start(int mode, int n, int cpu) { app->startGame((Mode)mode, n, cpu); }
    static void show(int s) { app->go((Screen)s); }
    static void special() { app->game.players[0].special = 1; }
    static void hurt(float d) { app->game.players[0].hp -= d; } static void yaw(float y, float p) { app->camYaw = y; app->camPitch = p; app->lookIdle = 0; } static void tp(float x, float z) { auto& p = app->game.players[0]; p.pos = {x, app->game.world.ground({x, 40, z}), z}; }
    static void bossHp(float k) { for (auto& e : app->game.enemies) if (e.kind == Kind::BOSS) e.hp = e.maxHp * k; } static void size(int s) { app->devSize = s; } static void god() { for (auto& p : app->game.players) p.invuln = 1e6f; }
};
extern "C" {
EMSCRIPTEN_KEEPALIVE int dev_state(int k) { return Dev::state(k); } EMSCRIPTEN_KEEPALIVE void dev_wave(int w) { Dev::wave(w); } EMSCRIPTEN_KEEPALIVE void dev_give(int w, int l) { Dev::give(w, l); } EMSCRIPTEN_KEEPALIVE void dev_start(int m, int n, int c) { Dev::start(m, n, c); } EMSCRIPTEN_KEEPALIVE void dev_show(int s) { Dev::show(s); }
EMSCRIPTEN_KEEPALIVE void dev_speed(float s) { app->devSpeed = s; } EMSCRIPTEN_KEEPALIVE void dev_pilot(int on) { app->pilot = on; } EMSCRIPTEN_KEEPALIVE void dev_special() { Dev::special(); } EMSCRIPTEN_KEEPALIVE void dev_hurt(float d) { Dev::hurt(d); } EMSCRIPTEN_KEEPALIVE void dev_yaw(float y, float p) { Dev::yaw(y, p); } EMSCRIPTEN_KEEPALIVE void dev_tp(float x, float z) { Dev::tp(x, z); } EMSCRIPTEN_KEEPALIVE void dev_boss(float k) { Dev::bossHp(k); } EMSCRIPTEN_KEEPALIVE void dev_god() { Dev::god(); }
}
#endif
