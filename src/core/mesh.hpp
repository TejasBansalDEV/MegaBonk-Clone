// CPU-side builder for flat-shaded low-poly meshes. Every triangle owns its
// vertices, so each facet keeps a crisp normal and its own colour.
#pragma once
#include "math.hpp"
#include <functional>
#include <vector>

struct Vertex {
    Vec3 p;
    int8_t n[4];   // normal, n[3] = wind sway weight (0..127)
    uint8_t c[4];  // sRGB colour, c[3] = glow (0 = lit normally, 255 = fully emissive)
};

struct Ring { Vec3 c; float rx, rz; };           // cross-section for loft()
using ColorFn = std::function<Color(Vec3 centre, Vec3 normal)>;

class MeshBuilder {
public:
    std::vector<Vertex> v;

    // State applied to everything added next.
    Color col{1, 1, 1, 1};
    float glow = 0, jitter = .05f, sway = 0;
    ColorFn paint;                                // overrides col when set

    explicit MeshBuilder(uint32_t seed = 7) : rng(seed) {}

    void push(const Xf& m) { stack.push_back(cur); cur = cur * m; }
    void pop() { cur = stack.back(); stack.pop_back(); }
    MeshBuilder& color(uint32_t hex, float g = 0, float j = .05f) { col = rgb(hex); glow = g; jitter = j; paint = nullptr; return *this; }
    MeshBuilder& color(Color c, float g = 0, float j = .05f) { col = c; glow = g; jitter = j; paint = nullptr; return *this; }

    void tri(Vec3 a, Vec3 b, Vec3 c);
    void quad(Vec3 a, Vec3 b, Vec3 c, Vec3 d) { triShade(a, b, c, d); }
    void box(Vec3 centre, Vec3 size, float bevel = 0);
    void lathe(const std::vector<Vec2>& profile, int segs, float phase = 0);   // (radius, height) spun around Y
    void cyl(Vec3 base, float r0, float r1, float h, int segs, float phase = 0);
    void cone(Vec3 base, float r, float h, int segs, float phase = 0) { cyl(base, r, 0, h, segs, phase); }
    void ball(Vec3 c, Vec3 r, int detail = 1, float lump = 0);                 // icosphere, optionally lumpy
    void sculpt(int detail, const std::function<Vec3(Vec3)>& shape);              // icosphere pushed through a shaping function
    void disc(Vec3 c, float rx, float ry, float depth, int segs = 10, float rot = 0); // flat ellipse facing +Z
    void loft(const std::vector<Ring>& rings, int segs, bool capA = true, bool capB = true, float phase = 0);
    void tube(const std::vector<Vec3>& path, float r0, float r1, int segs);
    void crystal(Vec3 base, float r, float h, int segs = 6);
    void extrude(const std::vector<Vec2>& poly, float depth);                  // convex or star-shaped XY outline, along Z
    void paw(float size, float depth);                                         // paw print facing +Z
    void append(const MeshBuilder& o);

    Rng rng;
private:
    Xf cur; std::vector<Xf> stack;
    void icosphere(int detail, const std::function<Vec3(Vec3)>& place);
    void triShade(Vec3 a, Vec3 b, Vec3 c, Vec3 d);
    void emit(Vec3 a, Vec3 b, Vec3 c, Color k, Vec3 n);
};
