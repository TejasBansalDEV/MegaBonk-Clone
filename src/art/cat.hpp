// The heroes: cat meshes for every coat, plus the procedural skeleton that animates them.
#pragma once
#include "../game/game.hpp"
#include "../gfx/renderer.hpp"

constexpr int COATS = 8, HATS = 8, SCARVES = 8, BLADES = 6;
extern const char *COAT_NAMES[COATS], *HAT_NAMES[HATS], *SCARF_NAMES[SCARVES], *BLADE_NAMES[BLADES];
extern const Color SCARF_COLORS[SCARVES];

struct Ribbon { // little verlet chain for scarf tails and the king's cape
    static constexpr int N = 6; Vec3 p[N], q[N]; bool ready = false;
    void step(Vec3 anchor, Vec3 wind, float seg, float dt);
};
enum class Mood : uint8_t { PLAY, HERO, CHEER, SLEEP };
struct CatAnim { // everything the rig needs; filled from a Player or posed by the menus
    Vec3 pos; float yaw = 0, time = 0, run = 0, stride = 0, lean = 0, air = 0, vy = 0, slide = 0, land = 0, swing = -1, swingYaw = 0, spin = 0, hurt = 0, ko = 0, spook = 0, stun = 0, wet = 0, giant = 1, scale = 1;
    int combo = 0, id = 0; Mood mood = Mood::PLAY; float moodT = 0, flash = 0, glow = 0; bool sword = true;
};
struct CatPoints { Vec3 head, neck, hand, swordBase, swordTip, chest; }; // handy anchors for effects

class CatRig {
public:
    void build(Renderer& r);
    CatPoints draw(Renderer& r, const Avatar& look, const CatAnim& a, Ribbon tails[2], float dt) const;
    MeshId head(int coat) const { return set[coat].head; }
    void portrait(Renderer& r, int cell, const Avatar& look) const;
    MeshId blade[BLADES], hat[HATS];
    static CatAnim fromPlayer(const Game& g, const Player& p, int id, struct CatSmooth& s, float dt);
private:
    struct Set { MeshId hips, chest, head, earL, earR, armU, armF, legU, legF, foot, tail[3], eye, eyeHappy, eyeDizzy; } set[COATS];
    MeshId scarf, ribbon, belt;
};
struct CatSmooth { float run = 0, air = 0, slide = 0, ko = 0; }; // eased weights so poses melt into each other
