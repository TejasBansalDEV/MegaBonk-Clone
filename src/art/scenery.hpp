// Turns a World into meshes: terrain, trees, castle, towers, clouds.
#pragma once
#include "../game/world.hpp"
#include "../gfx/renderer.hpp"

class Scenery {
public:
    void build(Renderer& r, const World& kingdom, const World& arena);
    void draw(Renderer& r, const World& w, float time, const std::vector<float>& cushionSquash) const;
private:
    std::vector<MeshId> chunks[2]; std::vector<std::pair<MeshId, Xf>> movers[2]; MeshId cloud[3], waterMesh, cushion, flag, birds; std::vector<Vec3> flags;
    void prop(MeshBuilder& m, const Prop& p); void castle(MeshBuilder& m); void terrain(Renderer& r, const World& w, int k);
};
