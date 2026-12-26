// The place the cats play in: terrain, colliders and prop placement.
// Pure data, so the same world drives the simulation, the art and the tests.
#pragma once
#include "../core/math.hpp"
#include <vector>

enum class PropType : uint8_t { TREE, TREE_PINK, PINE, BUSH, ROCK, TOWER, BOX, BOX_BIG, YARN, HOUSE, LAMP, CUSHION, STATUE, FLOWER, GRASS, MUSHROOM, WALL, WALL_TOWER, BRIDGE, SIGN, POST, FISHBOWL, ISLE, FENCE, SAUCER, CRATE_FISH, CATTAIL, LILY };

struct Prop { PropType type; Vec3 pos; float yaw = 0, scale = 1; int variant = 0; };
struct Collider {
    Vec3 c; float r = 0, hx = 0, hz = 0, yaw = 0, y0 = 0, y1 = 0; // r > 0: cylinder, otherwise a turned box
    bool walk = false;
};
struct Bridge { Vec3 c; float yaw, halfLen, halfW, arch; };
struct Cushion { Vec3 pos; float r; float power; };

class World {
public:
    enum Kind { KINGDOM, ARENA };
    static constexpr float WATER = -.55f, NO_GROUND = -500;
    Kind kind = KINGDOM; float radius = 61;
    std::vector<Prop> props; std::vector<Collider> colliders; std::vector<Bridge> bridges; std::vector<Cushion> cushions; std::vector<Vec3> chestSpots;

    void build(Kind k);
    float terrain(float x, float z) const;                      // bare ground height
    float ground(Vec3 p, float step = .55f) const;              // highest thing to stand on at or just above p.y
    Vec3 slope(float x, float z) const;                         // downhill direction scaled by steepness
    void collide(Vec3& p, float r) const;                       // push a body out of solid props and keep it inside
    bool inWater(Vec3 p) const;
    float river(float x, float z) const;                        // distance to the river's centre line
    float path(float x, float z) const;                         // signed distance inside a path (>0 inside)
    float plaza(float x, float z) const;
    std::vector<uint8_t> groundMasks(int size, float half) const;
    Vec3 randomSpot(Rng& r, Vec3 around, float minD, float maxD) const;

private:
    struct Seg { Vec2 a, b; float w; };
    std::vector<Seg> segs; std::vector<std::vector<int>> grid;
    static constexpr int GN = 20; static constexpr float GC = 8;
    static int cell(float v) { return std::min(GN - 1, std::max(0, (int)((v + GN * GC / 2) / GC))); }
    void addPath(const std::vector<Vec2>& pts, float w);
    void solid(Vec3 c, float r, float h, bool walk = false);
    void solidBox(Vec3 c, float hx, float hz, float yaw, float h, bool walk);
    void index(); void buildKingdom(); void buildArena();
};
