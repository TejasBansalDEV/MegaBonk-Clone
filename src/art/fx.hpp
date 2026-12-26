// Eye candy: particles, trails, warnings on the ground, floating numbers.
#pragma once
#include "foes.hpp"

class Fx {
public:
    void build(Renderer& r, FoeArt* f, CatRig* c) { foes = f; cats = c; buildMeshes(r); }
    void reset(); void onEvent(const Event& e, const Game& g); void update(float dt, const Game& g);
    void draw(Renderer& r, const Game& g, float time); void drawNumbers(Renderer& r) const;
    void trail(int i, const CatPoints& p, bool swinging, Color c);
    void burst(Vec3 p, int n, Color c, float speed, float size, int mesh = 0, float up = 4, float life = .6f, float glow = 0);
    void wave(Vec3 p, float r0, float r1, float dur, Color c, float width = .5f);
    void word(Vec3 p, const std::string& s, Color c, float size, float life = 1);
    float shake = 0; std::vector<float> squash; std::vector<std::pair<float, float>> dust; bool numbers = true;
    enum { PUFF, CUBE, STAR, HEART, SHARD, PAW };
private:
    struct Bit { Vec3 p, v; Color c; float size, t, life, spin, glow, grav; int mesh; }; struct Wave { Vec3 p; float r0, r1, t, dur, width; Color c; }; struct Word { Vec3 p; std::string s; Color c; float size, t, life, dx; };
    struct Trail { Vec3 a[16], b[16]; int n = 0; float fade = 0; Color c; } trails[2]; std::vector<Bit> bits; std::vector<Wave> waves; std::vector<Word> words; MeshId mesh[6]; FoeArt* foes = nullptr; CatRig* cats = nullptr; Rng rng{77}; float amb = 0;
    void buildMeshes(Renderer& r); void lane(Renderer& r, const World& w, Vec3 p, float yaw, float len, float half, float k); void disc(Renderer& r, const World& w, Vec3 p, float rad, float k, Color c, bool level = false); void cone(Renderer& r, const World& w, Vec3 p, float yaw, float half, float len, float k, Color c); void ringOn(Renderer& r, const World& w, Vec3 p, float rad, float width, Color c, bool add, bool level = false);
};
