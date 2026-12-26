// Meshes and animation for everything the cats fight.
#pragma once
#include "cat.hpp"

class FoeArt {
public:
    void build(Renderer& r);
    void draw(Renderer& r, const Enemy& e, float time) const;
    void drawBoss(Renderer& r, const Enemy& e, float time, Ribbon cape[3], float dt, bool defeated) const;
    void drawShot(Renderer& r, const Projectile& s, float time) const;
    MeshId dustbot(int part) const { return bot[part]; }
    MeshId yarn, fish, hairball, dustbag, drop, kitten, xpFish, xpBig, milk, bolt, scoop, bell, moon, shieldBell, coin, crystal, catnip, bootie, heart, star, paw, blanket, coat, spring, claw, stretch, whisker, chestBase, chestLid, plume;
private:
    MeshId bot[6], cuke[2], pug[6], wiz[4], dryer[3], balloon[2], up[6], boss[8], king[8], cable, plug, capePanel;
};
