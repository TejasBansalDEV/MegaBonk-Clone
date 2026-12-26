// WebGL2 renderer: instanced flat-shaded meshes, one shadowed sun, effect
// ribbons, bloom, and a signed-distance-field UI batch.
#pragma once
#include "../core/mesh.hpp"
#include <string>
#include <vector>

using MeshId = int;

struct Instance { float m[12]; uint8_t tint[4]; uint8_t fx[4]; }; // fx: flash, glow boost, -, -

struct FxVertex { Vec3 p; uint8_t c[4]; float u, v; };

struct Look {                       // everything that sets the mood of a scene
    Color skyTop = rgb(0x3f8fe0), skyLow = rgb(0xbfe6f5), fog = rgb(0xb4dcea);
    Color sun = rgb(0xfff0cf), ambSky = rgb(0xa9cdf5), ambGround = rgb(0x8f9a62);
    Vec3 sunDir = normalize({-.52f, .80f, -.40f});
    float sunPower = 1.34f, ambPower = .64f, fogNear = 55, fogFar = 190, fogMax = .82f;
};
struct View {
    Vec3 eye, target; float fov = 1.0f;
    Vec3 focus; float focusFade = 0;           // things between eye and focus turn see-through
    Vec3 shadowCentre; float shadowRadius = 34;
    float time = 0, hurt = 0, calm = 0;        // screen-space moods: red edge, dimming
    Look look;
};

enum FontId { FONT_TITLE = 0, FONT_BODY = 1 };
enum Align { LEFT = 0, CENTER = 1, RIGHT = 2 };
struct TextStyle { float outline = 0; Color outlineCol = rgb(0x16203a); float shadow = 0; Color shadowCol = {0, 0, 0, .35f}; Color bottom = {0, 0, 0, 0}; float rot = 0; };

class Renderer {
public:
    bool init();
    MeshId add(const MeshBuilder& b, bool terrain = false);
    void upload();                              // call once after every add()
    void resize(int w, int h, float sceneScale, int msaa);
    void setGround(const std::vector<uint8_t>& rgba, int size, float worldHalf); // path / plaza / shore masks

    // Per frame
    void begin();
    void draw(MeshId m, const Xf& x, Color tint = {1, 1, 1, 1}, float flash = 0, float glow = 0);
    void drawWater(MeshId m) { water = m; }
    void fxTri(Vec3 a, Vec3 b, Vec3 c, Color ca, Color cb, Color cc, bool add);
    void fxQuad(Vec3 a, Vec3 b, Vec3 c, Vec3 d, Color ca, Color cb, Color cc, Color cd, bool add);
    void fxGlow(Vec3 p, float r, Color c, bool add = true); // camera-facing soft disc
    void renderScene(const View& v);
    void renderIcon(int cell, MeshId m, const Xf& x);       // one-off render into the icon atlas
    void renderIcons(int cell, const std::vector<std::pair<MeshId, Xf>>& parts);

    // UI. Units are virtual pixels; see uiScale.
    float uiW = 1280, uiH = 720, uiScale = 1;
    float uiAlpha = 1; Vec2 uiShift{};          // applied to everything drawn
    void rect(float x, float y, float w, float h, float r, Color top, Color bottom, float border = 0, Color borderCol = {}, float rot = 0);
    void rect(float x, float y, float w, float h, float r, Color c) { rect(x, y, w, h, r, c, c); }
    void shadow(float x, float y, float w, float h, float r, float blur, Color c);
    void icon(int cell, float x, float y, float size, Color tint = {1, 1, 1, 1}, float rot = 0);
    void ring(float x, float y, float r, float thick, float from, float amount, Color c);
    void poly(const std::vector<Vec2>& p, Color c);
    float text(FontId f, const std::string& s, float x, float y, float size, Color c, Align a = LEFT, const TextStyle& st = {});
    float textWidth(FontId f, const std::string& s, float size);
    float paragraph(FontId f, const std::string& s, float x, float y, float width, float size, Color c, Align a = LEFT, float leading = 1.25f);
    void renderUi();

    bool project(Vec3 w, Vec2& out) const;      // world -> UI coordinates, false when behind the camera
    int fbW = 0, fbH = 0, drawCalls = 0, tris = 0;
    Mat4 viewProj; Vec3 camRight, camUp, camPos;

private:
    struct Mesh { int first, count; Vec3 c; float r; bool terrain; };
    struct Item { MeshId m; Instance i; Vec3 c; float r; };
    struct UiVertex { float x, y, u, v; uint8_t c[4], c2[4]; float p[4]; float mode; };
    struct Glyph { float u0, v0, u1, v1, ox, oy, w, h, adv; };
    std::vector<Vertex> verts; std::vector<Mesh> meshes; std::vector<Item> items;
    std::vector<FxVertex> fxA, fxB; std::vector<UiVertex> ui; std::vector<Instance> inst;
    std::vector<std::vector<int>> buckets;
    Glyph glyphs[2][256]; float fontAscent[2];
    MeshId water = -1;
    unsigned progMain = 0, progTerrain = 0, progWater = 0, progShadow = 0, progSky = 0, progFx = 0, progBloom = 0, progBlur = 0, progPost = 0, progUi = 0;
    unsigned vboMesh = 0, vboInst = 0, vboFx = 0, vboUi = 0, vaoMesh = 0, vaoFx = 0, vaoUi = 0, vaoNone = 0;
    unsigned fboMs = 0, rbCol = 0, rbDep = 0, fboScene = 0, texScene = 0, fboBloom[2] = {}, texBloom[2] = {}, fboShadow = 0, texShadow = 0;
    unsigned texFont = 0, texIcons = 0, fboIcons = 0, fboIconMs = 0, rbIconCol = 0, rbIconDep = 0, texGround = 0;
    int sw = 0, sh = 0, bw = 0, bh = 0; float groundHalf = 100;
    void drawItems(const std::vector<int>& vis, unsigned prog, int terrainPass);
    void setCommon(unsigned prog, const View& v, const Mat4& vp, const Mat4& svp, bool icon);
    void buildFonts();
    void uiQuad(const Vec2 p[4], const Vec2 uv[4], Color t, Color b, Color c2, const float pr[4], float mode);
};
