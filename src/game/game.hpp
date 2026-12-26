// The whole simulation. No rendering, audio or browser code in here: views
// read the public state and drain `events` once per frame.
#pragma once
#include "world.hpp"
#include <string>
#include <vector>

enum class Mode : uint8_t { ADVENTURE, DUEL };
enum class Difficulty : uint8_t { COZY, NORMAL, SPICY };
enum class Phase : uint8_t { READY, FIGHT, BREAK, BOSS_INTRO, BOSS, WON, LOST, ROUND_END, MATCH_END };

enum Weapon { W_SWORD, W_YARN, W_FISH, W_HAIRBALL, W_LASER, W_CATNIP, W_KITTENS, W_PURR, W_COUNT };
enum Passive { P_MILK, P_ZOOM, P_CLAWS, P_BELL, P_WHISKER, P_FLUFF, P_SPRING, P_BLANKET, P_MIDNIGHT, P_STRETCH, P_COUNT };
constexpr int MAX_LEVEL = 5;
struct UpgradeInfo { const char* name; const char* desc; const char* more; };
extern const UpgradeInfo WEAPON_INFO[W_COUNT], PASSIVE_INFO[P_COUNT];
struct Card { bool weapon; int id; int level; };             // level = the level you would reach

struct Avatar { uint8_t coat = 0, hat = 0, scarf = 0, blade = 0; };
struct Input { Vec2 move; float camYaw = 0; bool jump = false, slide = false, special = false, attack = false; };

struct Player {
    bool active = false, cpu = false, grounded = true, sliding = false, wet = false, ko = false, out = false, jumpHeld = false, slideHeld = false, attackHeld = false;
    Avatar look;
    Vec3 pos, vel; float yaw = 0, groundVy = 0;
    float hp = 100, maxHp = 100, shield = 0; int lives = 9, jumpsLeft = 0;
    float coyote = 0, jumpBuf = 0, slideT = 0, slideCd = 0, invuln = 0, hurtT = 9, koT = 0, wetT = 0, spookT = 9, spookCd = 0, stun = 0;
    float attackCd = 0, swingT = 9, swingDur = .36f, attackYaw = 0; int combo = 0; bool swingHit = true;
    float special = 0, specialT = 0;                         // charge 0..1, seconds of Blade Storm left
    float frenzyT = 0, giantT = 0, magnetT = 0;
    float stride = 0, landT = 9, airT = 0, lean = 0, idleT = 0, sinceHit = 9;
    uint8_t weapon[W_COUNT] = {}, passive[P_COUNT] = {}; float weaponT[W_COUNT] = {}; float orbit = 0; Vec3 laser; float laserOn = 0;
    int wins = 0; float botT = 0, botA = 0; int botPlan = 0;
};

enum class Kind : uint8_t { DUSTBOT, CUCUMBER, PUG, WIZARD, DRYER, BALLOON, UPRIGHT, BOSS, COUNT };
enum class EState : uint8_t { SPAWN, CHASE, WINDUP, ATTACK, RECOVER, DEAD };
enum class BossMove : uint8_t { NONE, CHARGE, SUCK, BOMBS, STOMP, SPIN, CALL };
struct Enemy {
    Kind kind; EState state = EState::SPAWN; uint32_t id = 0; bool elite = false, flying = false;
    Vec3 pos, vel, knock, aim; float yaw = 0, hp = 1, maxHp = 1, t = 0, radius = .7f, scale = 1, flash = 0, cd = 0, phase = 0, nap = 0, hitCd = 0, slow = 0;
    int shots = 0; BossMove move = BossMove::NONE; int step = 0; bool rage = false; float mouth = 0;
};
enum class Shot : uint8_t { WATER, YARN, FISH, HAIRBALL, DUSTBAG, PURR, SHOCK };
struct Projectile { Shot kind; Vec3 pos, vel, from; float t = 0, life = 3, dmg = 10, radius = .5f, arc = 0; int owner = 0, pierce = 1; bool hostile = false; uint32_t last[6] = {}; };
enum class Item : uint8_t { XP, XP_BIG, MILK, FRENZY, GIANT, MAGNET, NAP, SHIELD, YARNBALL, COIN };
struct Pickup { Item kind; Vec3 pos, vel; float t = 0; bool homing = false; int to = 0; bool gone = false; };
struct Chest { Vec3 pos; float yaw = 0; float openT = -1; bool golden = false; };
struct Blast { Vec3 pos; float r = 2, t = 0, dur = 1; float dmg = 10; int kind = 0; };       // delayed ground hit with a warning ring

enum class Ev : uint8_t { SWING, HIT, KILL, HURT, JUMP, LAND, SLIDE, XP, HEAL, POWER, LEVELUP, CHEST, SPECIAL, YARN, FISH, HORK, PURR, SPLASH, BOUNCE, BOOM, POP, BARK, ROAR, WAVE, SPOOK, KO, REVIVE, WIN, LOSE, SPAWN, WHOOSH, STOMP, BLOCK, COUNT, GO, SUCK, BOSS_DOWN, PICKCARD, THROW, WET };
struct Event { Ev type; Vec3 pos; float a = 0; int b = 0; Vec3 dir; };

class Game {
public:
    Mode mode = Mode::ADVENTURE; Difficulty diff = Difficulty::COZY; Phase phase = Phase::READY; World world; Rng rng{1};
    Player players[2]; int count = 1;
    std::vector<Enemy> enemies; std::vector<Projectile> shots; std::vector<Pickup> pickups; std::vector<Chest> chests; std::vector<Blast> blasts; std::vector<Event> events;
    float time = 0, phaseT = 0, waveT = 0, waveLen = 60, slowmo = 0; int wave = 1; bool endless = false;
    int level = 1, kills = 0, chain = 0, bestChain = 0; float xp = 0, xpNeed = 8, chainT = 0; double score = 0;
    int choosing = -1, pendingLevels = 0, pendingChest = -1; std::vector<Card> cards; bool chestCards = false;
    int round = 1, roundWinner = -1;

    void start(Mode m, int n, Difficulty d, const Avatar looks[2], bool cpu, uint32_t seed);
    void update(float dt, const Input in[2]);
    void choose(int i);
    void continueEndless();
    static const char* waveName(int w);
    const Enemy* boss() const;
    Vec3 focus() const;                      // where the shared camera should look
    float speedOf(const Player& p) const; float reachOf(const Player& p) const; float pickupRadius(const Player& p) const;
    void say(Ev e, Vec3 p, float a = 0, int b = 0, Vec3 d = {}) { events.push_back({e, p, a, b, d}); }

    // Test hooks
    Enemy& spawn(Kind k, Vec3 pos, bool elite = false);
    void hurtEnemy(Enemy& e, float dmg, Vec3 push, int by, bool canCrit = true);
    void gainXp(float v);
    void skipToWave(int w);

private:
    uint32_t nextId = 1; float spawnT = 0, itemT = 0; int eliteDone = 0; float bossScale = 1;
    void movePlayer(int i, const Input& in, float dt); void fight(int i, const Input& in, float dt); void weapons(int i, float dt);
    void updateEnemies(float dt); void updateBoss(Enemy& e, float dt); void updateShots(float dt); void updatePickups(float dt); void updateBlasts(float dt);
    void director(float dt); void updateDuel(float dt, Input in[2]); Input bot(int i, float dt); void resetRound();
    void hurtPlayer(int i, float dmg, Vec3 push); void knockOut(int i); void give(int i, Item k, Vec3 at);
    void drop(Item k, Vec3 p); void dealCards(bool chest); void beginWave(int w);
    int nearestPlayer(Vec3 p) const; int nearestEnemy(Vec3 p, float range, const uint32_t* skip = nullptr, int nskip = 0) const;
    void areaHit(Vec3 p, float r, float dmg, float push, int by); float damageOf(const Player& p) const; float hasteOf(const Player& p) const; float areaOf(const Player& p) const;
};
