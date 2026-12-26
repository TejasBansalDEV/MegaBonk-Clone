#include "renderer.hpp"
#include "shaders.hpp"
#include "fonts.gen.hpp"
#include <GLES3/gl3.h>
#include <cstdio>
#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunused-function"
#include "../../third_party/stb_truetype.h"
#pragma clang diagnostic pop

static const int SHADOW = 2048, ICONS = 1024, ICON_CELLS = 8, ATLAS = 1024;

static GLuint compile(GLenum t, const std::string& src) {
    GLuint s = glCreateShader(t); const char* p = src.c_str(); glShaderSource(s, 1, &p, nullptr); glCompileShader(s);
    GLint ok; glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) { char log[2048]; glGetShaderInfoLog(s, sizeof log, nullptr, log); std::printf("shader error: %s\n", log); }
    return s;
}
static GLuint program(const char* vs, const char* fs, const char* defs = "") {
    GLuint p = glCreateProgram();
    glAttachShader(p, compile(GL_VERTEX_SHADER, std::string(GLSL_HEAD) + defs + vs)); glAttachShader(p, compile(GL_FRAGMENT_SHADER, std::string(GLSL_HEAD) + defs + fs));
    glLinkProgram(p); GLint ok; glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) { char log[2048]; glGetProgramInfoLog(p, sizeof log, nullptr, log); std::printf("link error: %s\n", log); }
    return p;
}
static void u1(GLuint p, const char* n, float v) { glUniform1f(glGetUniformLocation(p, n), v); }
static void u1i(GLuint p, const char* n, int v) { glUniform1i(glGetUniformLocation(p, n), v); }
static void u2(GLuint p, const char* n, float a, float b) { glUniform2f(glGetUniformLocation(p, n), a, b); }
static void u3(GLuint p, const char* n, Vec3 v) { glUniform3f(glGetUniformLocation(p, n), v.x, v.y, v.z); }
static void u4(GLuint p, const char* n, float a, float b, float c, float d) { glUniform4f(glGetUniformLocation(p, n), a, b, c, d); }
static void uM(GLuint p, const char* n, const Mat4& m) { glUniformMatrix4fv(glGetUniformLocation(p, n), 1, GL_FALSE, m.m); }
static Vec3 lin(Color c, float k = 1) { return {std::pow(c.r, 2.2f) * k, std::pow(c.g, 2.2f) * k, std::pow(c.b, 2.2f) * k}; }
static void put(uint8_t* o, Color c) { o[0] = (uint8_t)(sat(c.r) * 255); o[1] = (uint8_t)(sat(c.g) * 255); o[2] = (uint8_t)(sat(c.b) * 255); o[3] = (uint8_t)(sat(c.a) * 255); }
static GLuint tex2d(int w, int h, GLenum internal, GLenum fmt, GLenum type, GLenum filter, const void* data = nullptr) {
    GLuint t; glGenTextures(1, &t); glBindTexture(GL_TEXTURE_2D, t); glTexImage2D(GL_TEXTURE_2D, 0, internal, w, h, 0, fmt, type, data);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); return t;
}

bool Renderer::init() {
    progMain = program(VS_MESH, FS_MESH); progTerrain = program(VS_MESH, FS_MESH, "#define TERRAIN\n"); progWater = program(VS_MESH, FS_MESH, "#define WATER\n");
    progShadow = program(VS_MESH, FS_SHADOW, "#define SHADOW\n"); progSky = program(VS_FULL, FS_SKY); progFx = program(VS_FX, FS_FX);
    progBloom = program(VS_FULL, FS_BLOOM); progBlur = program(VS_FULL, FS_BLUR); progPost = program(VS_FULL, FS_POST); progUi = program(VS_UI, FS_UI);
    glGenBuffers(1, &vboMesh); glGenBuffers(1, &vboInst); glGenBuffers(1, &vboFx); glGenBuffers(1, &vboUi);
    glGenVertexArrays(1, &vaoMesh); glGenVertexArrays(1, &vaoFx); glGenVertexArrays(1, &vaoUi); glGenVertexArrays(1, &vaoNone);

    glBindVertexArray(vaoFx); glBindBuffer(GL_ARRAY_BUFFER, vboFx);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, 0, sizeof(FxVertex), (void*)0);
    glEnableVertexAttribArray(1); glVertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, 1, sizeof(FxVertex), (void*)12);
    glEnableVertexAttribArray(2); glVertexAttribPointer(2, 2, GL_FLOAT, 0, sizeof(FxVertex), (void*)16);
    glBindVertexArray(vaoUi); glBindBuffer(GL_ARRAY_BUFFER, vboUi);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 4, GL_FLOAT, 0, sizeof(UiVertex), (void*)0);
    glEnableVertexAttribArray(1); glVertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, 1, sizeof(UiVertex), (void*)16);
    glEnableVertexAttribArray(2); glVertexAttribPointer(2, 4, GL_UNSIGNED_BYTE, 1, sizeof(UiVertex), (void*)20);
    glEnableVertexAttribArray(3); glVertexAttribPointer(3, 4, GL_FLOAT, 0, sizeof(UiVertex), (void*)24);
    glEnableVertexAttribArray(4); glVertexAttribPointer(4, 1, GL_FLOAT, 0, sizeof(UiVertex), (void*)40);

    texShadow = tex2d(SHADOW, SHADOW, GL_DEPTH_COMPONENT24, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
    glGenFramebuffers(1, &fboShadow); glBindFramebuffer(GL_FRAMEBUFFER, fboShadow); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, texShadow, 0);
    GLenum none = GL_NONE; glDrawBuffers(1, &none);

    texIcons = tex2d(ICONS, ICONS, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, GL_LINEAR);
    glGenFramebuffers(1, &fboIcons); glBindFramebuffer(GL_FRAMEBUFFER, fboIcons); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texIcons, 0);
    glClearColor(0, 0, 0, 0); glClear(GL_COLOR_BUFFER_BIT);
    int cell = ICONS / ICON_CELLS;
    glGenFramebuffers(1, &fboIconMs); glBindFramebuffer(GL_FRAMEBUFFER, fboIconMs);
    glGenRenderbuffers(1, &rbIconCol); glBindRenderbuffer(GL_RENDERBUFFER, rbIconCol); glRenderbufferStorageMultisample(GL_RENDERBUFFER, 4, GL_RGBA8, cell, cell); glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, rbIconCol);
    glGenRenderbuffers(1, &rbIconDep); glBindRenderbuffer(GL_RENDERBUFFER, rbIconDep); glRenderbufferStorageMultisample(GL_RENDERBUFFER, 4, GL_DEPTH_COMPONENT24, cell, cell); glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, rbIconDep);

    uint8_t blank[4] = {0, 0, 0, 0}; texGround = tex2d(1, 1, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, GL_LINEAR, blank);
    glGenFramebuffers(1, &fboMs); glGenFramebuffers(1, &fboScene); glGenFramebuffers(2, fboBloom);
    buildFonts();
    return glGetError() == GL_NO_ERROR;
}

MeshId Renderer::add(const MeshBuilder& b, bool terrain) {
    Mesh m; m.first = (int)verts.size(); m.count = (int)b.v.size(); m.terrain = terrain;
    Vec3 lo{1e9f, 1e9f, 1e9f}, hi = -lo; for (auto& v : b.v) { lo = {std::min(lo.x, v.p.x), std::min(lo.y, v.p.y), std::min(lo.z, v.p.z)}; hi = {std::max(hi.x, v.p.x), std::max(hi.y, v.p.y), std::max(hi.z, v.p.z)}; }
    if (b.v.empty()) lo = hi = {};
    m.c = (lo + hi) * .5f; m.r = 0; for (auto& v : b.v) m.r = std::max(m.r, length(v.p - m.c));
    verts.insert(verts.end(), b.v.begin(), b.v.end()); meshes.push_back(m); return (int)meshes.size() - 1;
}
void Renderer::upload() {
    glBindVertexArray(vaoMesh); glBindBuffer(GL_ARRAY_BUFFER, vboMesh); glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(Vertex), verts.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, 0, sizeof(Vertex), (void*)0);
    glEnableVertexAttribArray(1); glVertexAttribPointer(1, 4, GL_BYTE, 1, sizeof(Vertex), (void*)12);
    glEnableVertexAttribArray(2); glVertexAttribPointer(2, 4, GL_UNSIGNED_BYTE, 1, sizeof(Vertex), (void*)16);
    for (int i = 3; i < 8; i++) { glEnableVertexAttribArray(i); glVertexAttribDivisor(i, 1); }
    buckets.resize(meshes.size());
    std::vector<Vertex>().swap(verts);
}
void Renderer::setGround(const std::vector<uint8_t>& d, int size, float half) {
    glDeleteTextures(1, &texGround); texGround = tex2d(size, size, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, GL_LINEAR, d.data()); groundHalf = half;
}

void Renderer::resize(int w, int h, float scale, int msaa) {
    fbW = w; fbH = h; sw = std::max(16, (int)(w * scale)); sh = std::max(16, (int)(h * scale)); bw = std::max(8, sw / 4); bh = std::max(8, sh / 4);
    GLint maxS = 4; glGetIntegerv(GL_MAX_SAMPLES, &maxS); msaa = std::min(msaa, (int)maxS);
    if (rbCol) { glDeleteRenderbuffers(1, &rbCol); glDeleteRenderbuffers(1, &rbDep); glDeleteTextures(1, &texScene); glDeleteTextures(2, texBloom); }
    glBindFramebuffer(GL_FRAMEBUFFER, fboMs);
    glGenRenderbuffers(1, &rbCol); glBindRenderbuffer(GL_RENDERBUFFER, rbCol); glRenderbufferStorageMultisample(GL_RENDERBUFFER, msaa, GL_RGBA8, sw, sh); glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, rbCol);
    glGenRenderbuffers(1, &rbDep); glBindRenderbuffer(GL_RENDERBUFFER, rbDep); glRenderbufferStorageMultisample(GL_RENDERBUFFER, msaa, GL_DEPTH_COMPONENT24, sw, sh); glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, rbDep);
    texScene = tex2d(sw, sh, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, GL_LINEAR);
    glBindFramebuffer(GL_FRAMEBUFFER, fboScene); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texScene, 0);
    for (int i = 0; i < 2; i++) { texBloom[i] = tex2d(bw, bh, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, GL_LINEAR); glBindFramebuffer(GL_FRAMEBUFFER, fboBloom[i]); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texBloom[i], 0); }
}

void Renderer::begin() { items.clear(); fxA.clear(); fxB.clear(); water = -1; drawCalls = 0; tris = 0; }

static Instance makeInst(const Xf& x, Color t, float flash, float glow) {
    Instance i{{x.x.x, x.y.x, x.z.x, x.t.x, x.x.y, x.y.y, x.z.y, x.t.y, x.x.z, x.y.z, x.z.z, x.t.z}, {}, {}};
    put(i.tint, {t.r * .5f, t.g * .5f, t.b * .5f, t.a}); // stored halved so tints can brighten up to 2x
    i.fx[0] = (uint8_t)(sat(flash) * 255); i.fx[1] = (uint8_t)(sat(glow) * 255); i.fx[2] = i.fx[3] = 0; return i;
}
void Renderer::draw(MeshId m, const Xf& x, Color t, float flash, float glow) {
    if (m < 0) return;
    const Mesh& k = meshes[m]; float s = std::sqrt(std::max(dot(x.x, x.x), std::max(dot(x.y, x.y), dot(x.z, x.z))));
    items.push_back({m, makeInst(x, t, flash, glow), x.pt(k.c), k.r * s});
}
void Renderer::fxTri(Vec3 a, Vec3 b, Vec3 c, Color ca, Color cb, Color cc, bool add) {
    FxVertex v[3]; Vec3 p[3] = {a, b, c}; Color k[3] = {ca, cb, cc};
    for (int i = 0; i < 3; i++) { v[i].p = p[i]; put(v[i].c, k[i]); v[i].u = v[i].v = 0; }
    auto& o = add ? fxB : fxA; o.insert(o.end(), v, v + 3);
}
void Renderer::fxQuad(Vec3 a, Vec3 b, Vec3 c, Vec3 d, Color ca, Color cb, Color cc, Color cd, bool add) { fxTri(a, b, c, ca, cb, cc, add); fxTri(a, c, d, ca, cc, cd, add); }
void Renderer::fxGlow(Vec3 p, float r, Color c, bool add) {
    Vec3 R = camRight * r, U = camUp * r; Vec3 q[4] = {p - R - U, p + R - U, p + R + U, p - R + U}; float uv[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
    auto& o = add ? fxB : fxA; int idx[6] = {0, 1, 2, 0, 2, 3};
    for (int i : idx) { FxVertex v; v.p = q[i]; put(v.c, c); v.u = uv[i][0]; v.v = uv[i][1]; o.push_back(v); }
}

void Renderer::drawItems(const std::vector<int>& vis, unsigned prog, int terrainPass) {
    (void)prog; std::vector<int> used;
    for (int i : vis) { MeshId m = items[i].m; if (terrainPass >= 0 && (int)meshes[m].terrain != terrainPass) continue; if (buckets[m].empty()) used.push_back(m); buckets[m].push_back(i); }
    if (used.empty()) return;
    inst.clear(); std::vector<int> start; for (int m : used) { start.push_back((int)inst.size()); for (int i : buckets[m]) inst.push_back(items[i].i); }
    glBindVertexArray(vaoMesh); glBindBuffer(GL_ARRAY_BUFFER, vboInst); glBufferData(GL_ARRAY_BUFFER, inst.size() * sizeof(Instance), inst.data(), GL_STREAM_DRAW);
    for (size_t k = 0; k < used.size(); k++) {
        size_t o = start[k] * sizeof(Instance); int n = (int)buckets[used[k]].size(); const Mesh& m = meshes[used[k]];
        for (int a = 0; a < 3; a++) glVertexAttribPointer(3 + a, 4, GL_FLOAT, 0, sizeof(Instance), (void*)(o + a * 16));
        glVertexAttribPointer(6, 4, GL_UNSIGNED_BYTE, 1, sizeof(Instance), (void*)(o + 48)); glVertexAttribPointer(7, 4, GL_UNSIGNED_BYTE, 1, sizeof(Instance), (void*)(o + 52));
        glDrawArraysInstanced(GL_TRIANGLES, m.first, m.count, n); drawCalls++; tris += m.count / 3 * n; buckets[used[k]].clear();
    }
}
void Renderer::setCommon(unsigned p, const View& v, const Mat4& vp, const Mat4& svp, bool icon) {
    const Look& L = v.look; glUseProgram(p);
    uM(p, "uVP", vp); uM(p, "uSVP", svp); u1(p, "uTime", v.time); u3(p, "uEye", v.eye); u3(p, "uSunDir", L.sunDir); u3(p, "uSun", lin(L.sun, L.sunPower));
    u3(p, "uAmbSky", lin(L.ambSky, L.ambPower)); u3(p, "uAmbGround", lin(L.ambGround, L.ambPower)); u3(p, "uFog", lin(L.fog)); u4(p, "uFogP", L.fogNear, L.fogFar, L.fogMax, 0);
    u3(p, "uFocus", v.focus); u1(p, "uFade", v.focusFade); u1(p, "uIcon", icon); u1(p, "uGroundHalf", groundHalf); u1(p, "uTexel", 1.f / SHADOW);
    u1i(p, "uShadow", 0); u1i(p, "uGround", 1);
}

static bool inFrustum(const Mat4& m, Vec3 c, float r) {
    auto row = [&](int a, float s) { float x = m.m[3] + s * m.m[a], y = m.m[7] + s * m.m[4 + a], z = m.m[11] + s * m.m[8 + a], w = m.m[15] + s * m.m[12 + a]; return x * c.x + y * c.y + z * c.z + w > -r * std::sqrt(x * x + y * y + z * z); };
    return row(0, 1) && row(0, -1) && row(1, 1) && row(1, -1) && row(2, 1);
}

void Renderer::renderScene(const View& v) {
    float aspect = fbW / (float)std::max(1, fbH);
    Mat4 V = lookAt(v.eye, v.target), P = perspective(v.fov, aspect, .15f, 420); viewProj = P * V; camPos = v.eye;
    Vec3 f = normalize(v.target - v.eye); camRight = normalize(cross(f, {0, 1, 0})); camUp = cross(camRight, f);

    // Sun matrix, snapped to whole texels so shadow edges do not crawl.
    float R = v.shadowRadius; Mat4 lv = lookAt(v.look.sunDir * 90, {0, 0, 0}); Vec3 c = v.shadowCentre;
    float lx = lv.m[0] * c.x + lv.m[4] * c.y + lv.m[8] * c.z, ly = lv.m[1] * c.x + lv.m[5] * c.y + lv.m[9] * c.z, px = 2 * R / SHADOW;
    lv.m[12] = -std::round(lx / px) * px; lv.m[13] = -std::round(ly / px) * px; Mat4 svp = ortho(2 * R, 2 * R, 1, 220) * lv;

    std::vector<int> vis; vis.reserve(items.size());
    for (size_t i = 0; i < items.size(); i++) if (!meshes[items[i].m].terrain && inFrustum(svp, items[i].c, items[i].r)) vis.push_back((int)i);
    glDisable(GL_BLEND); glEnable(GL_DEPTH_TEST); glDepthMask(GL_TRUE); glDepthFunc(GL_LEQUAL); glEnable(GL_CULL_FACE); glCullFace(GL_BACK);
    glBindFramebuffer(GL_FRAMEBUFFER, fboShadow); glViewport(0, 0, SHADOW, SHADOW); glClear(GL_DEPTH_BUFFER_BIT);
    glEnable(GL_POLYGON_OFFSET_FILL); glPolygonOffset(1.6f, 3);
    glUseProgram(progShadow); uM(progShadow, "uVP", svp); u1(progShadow, "uTime", v.time); drawItems(vis, progShadow, 0); glDisable(GL_POLYGON_OFFSET_FILL);

    glBindFramebuffer(GL_FRAMEBUFFER, fboMs); glViewport(0, 0, sw, sh); glClearColor(0, 0, 0, 0); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, texShadow); glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, texGround);
    vis.clear(); for (size_t i = 0; i < items.size(); i++) if (inFrustum(viewProj, items[i].c, items[i].r)) vis.push_back((int)i);
    setCommon(progMain, v, viewProj, svp, false); drawItems(vis, progMain, 0);
    setCommon(progTerrain, v, viewProj, svp, false); drawItems(vis, progTerrain, 1);
    { // sky fills whatever is left
        GLuint p = progSky; glUseProgram(p); glBindVertexArray(vaoNone); float t = std::tan(v.fov / 2);
        u3(p, "uFwd", f); u3(p, "uRight", camRight * (t * aspect)); u3(p, "uUp", camUp * t); u3(p, "uTop", {v.look.skyTop.r, v.look.skyTop.g, v.look.skyTop.b}); u3(p, "uLow", {v.look.skyLow.r, v.look.skyLow.g, v.look.skyLow.b});
        u3(p, "uSunDir", v.look.sunDir); u3(p, "uSunC", {v.look.sun.r, v.look.sun.g, v.look.sun.b}); glDrawArrays(GL_TRIANGLES, 0, 3);
    }
    if (water >= 0) {
        setCommon(progWater, v, viewProj, svp, false); Instance i = makeInst(Xf{}, {1, 1, 1, 1}, 0, 0); const Mesh& m = meshes[water];
        glBindVertexArray(vaoMesh); glBindBuffer(GL_ARRAY_BUFFER, vboInst); glBufferData(GL_ARRAY_BUFFER, sizeof i, &i, GL_STREAM_DRAW);
        for (int a = 0; a < 3; a++) glVertexAttribPointer(3 + a, 4, GL_FLOAT, 0, sizeof i, (void*)(size_t)(a * 16));
        glVertexAttribPointer(6, 4, GL_UNSIGNED_BYTE, 1, sizeof i, (void*)48); glVertexAttribPointer(7, 4, GL_UNSIGNED_BYTE, 1, sizeof i, (void*)52);
        glDrawArraysInstanced(GL_TRIANGLES, m.first, m.count, 1); drawCalls++;
    }
    if (!fxA.empty() || !fxB.empty()) {
        glUseProgram(progFx); uM(progFx, "uVP", viewProj); glBindVertexArray(vaoFx); glBindBuffer(GL_ARRAY_BUFFER, vboFx);
        glBufferData(GL_ARRAY_BUFFER, (fxA.size() + fxB.size()) * sizeof(FxVertex), nullptr, GL_STREAM_DRAW);
        if (!fxA.empty()) glBufferSubData(GL_ARRAY_BUFFER, 0, fxA.size() * sizeof(FxVertex), fxA.data());
        if (!fxB.empty()) glBufferSubData(GL_ARRAY_BUFFER, fxA.size() * sizeof(FxVertex), fxB.size() * sizeof(FxVertex), fxB.data());
        glEnable(GL_BLEND); glDepthMask(GL_FALSE); glDisable(GL_CULL_FACE);
        glBlendFuncSeparate(GL_ONE, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE_MINUS_SRC_ALPHA); if (!fxA.empty()) glDrawArrays(GL_TRIANGLES, 0, (int)fxA.size());
        glBlendFuncSeparate(GL_ONE, GL_ONE, GL_ONE, GL_ONE); if (!fxB.empty()) glDrawArrays(GL_TRIANGLES, (int)fxA.size(), (int)fxB.size());
        drawCalls += 2; glDisable(GL_BLEND); glDepthMask(GL_TRUE); glEnable(GL_CULL_FACE);
    }
    // Resolve, bloom, grade.
    glBindFramebuffer(GL_READ_FRAMEBUFFER, fboMs); glBindFramebuffer(GL_DRAW_FRAMEBUFFER, fboScene); glBlitFramebuffer(0, 0, sw, sh, 0, 0, sw, sh, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    GLenum att[2] = {GL_COLOR_ATTACHMENT0, GL_DEPTH_ATTACHMENT}; glInvalidateFramebuffer(GL_READ_FRAMEBUFFER, 2, att);
    glDisable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE); glBindVertexArray(vaoNone); glActiveTexture(GL_TEXTURE0);
    glViewport(0, 0, bw, bh); glBindFramebuffer(GL_FRAMEBUFFER, fboBloom[0]); glUseProgram(progBloom); u1i(progBloom, "uT", 0); u2(progBloom, "uPx", 1.f / sw, 1.f / sh); glBindTexture(GL_TEXTURE_2D, texScene); glDrawArrays(GL_TRIANGLES, 0, 3);
    glUseProgram(progBlur); u1i(progBlur, "uT", 0);
    for (int i = 0; i < 4; i++) { float k = i < 2 ? 1.f : 2.1f; glBindFramebuffer(GL_FRAMEBUFFER, fboBloom[(i + 1) & 1]); glBindTexture(GL_TEXTURE_2D, texBloom[i & 1]); u2(progBlur, "uPx", i & 1 ? 0 : k / bw, i & 1 ? k / bh : 0); glDrawArrays(GL_TRIANGLES, 0, 3); }
    glBindFramebuffer(GL_FRAMEBUFFER, 0); glViewport(0, 0, fbW, fbH); glUseProgram(progPost); u1i(progPost, "uT", 0); u1i(progPost, "uB", 1); u1(progPost, "uHurt", v.hurt); u1(progPost, "uCalm", v.calm); u1(progPost, "uTime", v.time);
    glBindTexture(GL_TEXTURE_2D, texScene); glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, texBloom[0]); glDrawArrays(GL_TRIANGLES, 0, 3); glActiveTexture(GL_TEXTURE0);
}

void Renderer::renderIcons(int cell, const std::vector<std::pair<MeshId, Xf>>& parts) {
    begin(); for (auto& p : parts) draw(p.first, p.second);
    int s = ICONS / ICON_CELLS; View v; v.eye = {1.6f, 1.5f, 3.2f}; v.target = {0, 0, 0}; v.fov = .56f; v.look.sunDir = normalize({.25f, .8f, .6f}); v.look.sunPower = 1.5f; v.look.ambPower = .9f;
    Mat4 vp = perspective(v.fov, 1, .1f, 20) * lookAt(v.eye, v.target);
    glBindFramebuffer(GL_FRAMEBUFFER, fboIconMs); glViewport(0, 0, s, s); glEnable(GL_DEPTH_TEST); glDepthMask(GL_TRUE); glEnable(GL_CULL_FACE); glDisable(GL_BLEND); glClearColor(0, 0, 0, 0); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, texShadow); glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, texGround);
    std::vector<int> vis; for (size_t i = 0; i < items.size(); i++) vis.push_back((int)i);
    setCommon(progMain, v, vp, Mat4{}, true); drawItems(vis, progMain, -1);
    int x = (cell % ICON_CELLS) * s, y = (cell / ICON_CELLS) * s;
    glBindFramebuffer(GL_READ_FRAMEBUFFER, fboIconMs); glBindFramebuffer(GL_DRAW_FRAMEBUFFER, fboIcons);
    // A multisample resolve must be 1:1 and unshifted, so go through the scene texture.
    static GLuint tmpF = 0, tmpT = 0; if (!tmpF) { tmpT = tex2d(s, s, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, GL_LINEAR); glGenFramebuffers(1, &tmpF); glBindFramebuffer(GL_FRAMEBUFFER, tmpF); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tmpT, 0); }
    glBindFramebuffer(GL_READ_FRAMEBUFFER, fboIconMs); glBindFramebuffer(GL_DRAW_FRAMEBUFFER, tmpF); glBlitFramebuffer(0, 0, s, s, 0, 0, s, s, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, tmpF); glBindFramebuffer(GL_DRAW_FRAMEBUFFER, fboIcons); glBlitFramebuffer(0, 0, s, s, x, y, x + s, y + s, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    begin();
}
void Renderer::renderIcon(int cell, MeshId m, const Xf& x) { renderIcons(cell, {{m, x}}); }

bool Renderer::project(Vec3 w, Vec2& o) const {
    const float* m = viewProj.m; float cw = m[3] * w.x + m[7] * w.y + m[11] * w.z + m[15]; if (cw < .1f) return false;
    float x = (m[0] * w.x + m[4] * w.y + m[8] * w.z + m[12]) / cw, y = (m[1] * w.x + m[5] * w.y + m[9] * w.z + m[13]) / cw;
    o = {(x * .5f + .5f) * uiW, (.5f - y * .5f) * uiH}; return true;
}

// ---- UI --------------------------------------------------------------------
static const float FS = 48; static const int PAD = 10;
void Renderer::buildFonts() {
    std::vector<uint8_t> atlas(ATLAS * ATLAS, 0); int x = 1, y = 1, row = 0;
    const unsigned char* data[2] = {FONT_LILITA, FONT_FREDOKA};
    for (int f = 0; f < 2; f++) {
        stbtt_fontinfo info; stbtt_InitFont(&info, data[f], 0); float s = stbtt_ScaleForPixelHeight(&info, FS); int asc, desc, gap; stbtt_GetFontVMetrics(&info, &asc, &desc, &gap); fontAscent[f] = asc * s;
        for (int c = 0; c < 256; c++) {
            Glyph& g = glyphs[f][c]; g = {}; int cp = c; if (c == 1) cp = 0x2022; else if (c == 2) cp = 0xd7; else if (c < 32 || c > 126) continue; // \1 bullet, \2 times sign
            int adv, lsb; stbtt_GetCodepointHMetrics(&info, cp, &adv, &lsb); g.adv = adv * s;
            int w, h, ox, oy; unsigned char* b = stbtt_GetCodepointSDF(&info, s, cp, PAD, 128, 128.f / PAD, &w, &h, &ox, &oy); if (!b) continue;
            if (x + w + 1 > ATLAS) { x = 1; y += row + 1; row = 0; } row = std::max(row, h);
            for (int j = 0; j < h && y + j < ATLAS; j++) std::memcpy(&atlas[(y + j) * ATLAS + x], b + j * w, w);
            g.u0 = x / (float)ATLAS; g.v0 = y / (float)ATLAS; g.u1 = (x + w) / (float)ATLAS; g.v1 = (y + h) / (float)ATLAS; g.ox = (float)ox; g.oy = (float)oy; g.w = (float)w; g.h = (float)h; x += w + 1; stbtt_FreeSDF(b, nullptr);
        }
    }
    if (y + row > ATLAS) std::printf("font atlas overflow\n");
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1); texFont = tex2d(ATLAS, ATLAS, GL_R8, GL_RED, GL_UNSIGNED_BYTE, GL_LINEAR, atlas.data()); glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
}
void Renderer::uiQuad(const Vec2 p[4], const Vec2 uv[4], Color t, Color b, Color c2, const float pr[4], float mode) {
    t.a *= uiAlpha; b.a *= uiAlpha; c2.a *= uiAlpha; UiVertex v[4];
    for (int i = 0; i < 4; i++) { v[i].x = p[i].x + uiShift.x; v[i].y = p[i].y + uiShift.y; v[i].u = uv[i].x; v[i].v = uv[i].y; put(v[i].c, i < 2 ? t : b); put(v[i].c2, c2); std::memcpy(v[i].p, pr, 16); v[i].mode = mode; }
    UiVertex o[6] = {v[0], v[1], v[2], v[0], v[2], v[3]}; ui.insert(ui.end(), o, o + 6);
}
static void rotCorners(Vec2 c, float hw, float hh, float rot, Vec2 out[4]) {
    float s = std::sin(rot), k = std::cos(rot); Vec2 q[4] = {{-hw, -hh}, {hw, -hh}, {hw, hh}, {-hw, hh}};
    for (int i = 0; i < 4; i++) out[i] = {c.x + q[i].x * k - q[i].y * s, c.y + q[i].x * s + q[i].y * k};
}
void Renderer::rect(float x, float y, float w, float h, float r, Color t, Color b, float border, Color bc, float rot) {
    Vec2 p[4], uv[4]; rotCorners({x + w / 2, y + h / 2}, w / 2 + 1, h / 2 + 1, rot, p); rotCorners({0, 0}, w / 2 + 1, h / 2 + 1, 0, uv); float k[4] = {w / 2, h / 2, std::min(r, std::min(w, h) / 2), border}; uiQuad(p, uv, t, b, bc, k, 0);
}
void Renderer::shadow(float x, float y, float w, float h, float r, float blur, Color c) {
    Vec2 p[4], uv[4]; rotCorners({x + w / 2, y + h / 2}, w / 2 + blur, h / 2 + blur, 0, p); rotCorners({0, 0}, w / 2 + blur, h / 2 + blur, 0, uv); float k[4] = {w / 2, h / 2, r, blur}; uiQuad(p, uv, c, c, c, k, 3);
}
void Renderer::icon(int cell, float x, float y, float s, Color t, float rot) {
    float k = 1.f / ICON_CELLS, u = (cell % ICON_CELLS) * k, v = (cell / ICON_CELLS) * k; Vec2 p[4]; rotCorners({x + s / 2, y + s / 2}, s / 2, s / 2, rot, p);
    Vec2 uv[4] = {{u, v + k}, {u + k, v + k}, {u + k, v}, {u, v}}; float pr[4] = {}; uiQuad(p, uv, t, t, t, pr, 2);
}
void Renderer::ring(float x, float y, float r, float th, float from, float amt, Color c) { Vec2 p[4], uv[4]; rotCorners({x, y}, r + 1, r + 1, 0, p); rotCorners({0, 0}, r + 1, r + 1, 0, uv); float k[4] = {r, th, from, amt}; uiQuad(p, uv, c, c, c, k, 4); }
void Renderer::poly(const std::vector<Vec2>& q, Color c) { for (size_t i = 1; i + 1 < q.size(); i++) { Vec2 p[4] = {q[0], q[i], q[i + 1], q[i + 1]}, uv[4]; float k[4] = {}; uiQuad(p, uv, c, c, c, k, 5); } }
float Renderer::textWidth(FontId f, const std::string& s, float size) { float w = 0; for (unsigned char c : s) w += glyphs[f][c].adv; return w * size / FS; }
float Renderer::text(FontId f, const std::string& s, float x, float y, float size, Color c, Align a, const TextStyle& st) {
    float k = size / FS, w = textWidth(f, s, size); Vec2 pivot{x, y}; if (a == CENTER) x -= w / 2; else if (a == RIGHT) x -= w;
    float sn = std::sin(st.rot), cs = std::cos(st.rot); Color bot = st.bottom.a > 0 ? st.bottom : c;
    auto pass = [&](Vec2 off, Color top, Color bottom, Color oc, float outline) {
        float pen = x, base = y + fontAscent[f] * k; float pr[4] = {outline, 0, 0, 0};
        for (unsigned char ch : s) {
            const Glyph& g = glyphs[f][ch];
            if (g.w > 0) {
                float x0 = pen + g.ox * k, y0 = base + g.oy * k, x1 = x0 + g.w * k, y1 = y0 + g.h * k; Vec2 p[4] = {{x0, y0}, {x1, y0}, {x1, y1}, {x0, y1}}, uv[4] = {{g.u0, g.v0}, {g.u1, g.v0}, {g.u1, g.v1}, {g.u0, g.v1}};
                if (st.rot != 0) for (auto& q : p) { Vec2 d = q - pivot; q = {pivot.x + d.x * cs - d.y * sn, pivot.y + d.x * sn + d.y * cs}; }
                for (auto& q : p) q = q + off; uiQuad(p, uv, top, bottom, oc, pr, 1);
            }
            pen += g.adv * k;
        }
    };
    float o = clampf(st.outline / (size / FS) / PAD * .5f, 0, .47f); // outline given in UI pixels
    if (st.shadow > 0) pass({0, st.shadow}, st.shadowCol, st.shadowCol, st.shadowCol, o);
    if (o > 0) pass({0, 0}, st.outlineCol, st.outlineCol, st.outlineCol, o); // outlines first so neighbours never overlap a fill
    pass({0, 0}, c, bot, c, 0); return w;
}
float Renderer::paragraph(FontId f, const std::string& s, float x, float y, float width, float size, Color c, Align a, float leading) {
    std::string line, word; float yy = y; auto flush = [&] { if (!line.empty()) { text(f, line, a == CENTER ? x + width / 2 : x, yy, size, c, a); yy += size * leading; line.clear(); } };
    for (size_t i = 0; i <= s.size(); i++) {
        char ch = i < s.size() ? s[i] : ' ';
        if (ch == ' ' || ch == '\n') { std::string t = line.empty() ? word : line + " " + word; if (textWidth(f, t, size) > width && !line.empty()) { flush(); line = word; } else line = t; word.clear(); if (ch == '\n') flush(); } else word += ch;
    }
    flush(); return yy - y;
}
void Renderer::renderUi() {
    if (ui.empty()) return;
    glBindFramebuffer(GL_FRAMEBUFFER, 0); glViewport(0, 0, fbW, fbH); glDisable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE); glEnable(GL_BLEND); glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    glUseProgram(progUi); u2(progUi, "uS", 2 / uiW, 2 / uiH); u1i(progUi, "uFont", 0); u1i(progUi, "uIcons", 1); glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, texIcons); glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, texFont);
    glBindVertexArray(vaoUi); glBindBuffer(GL_ARRAY_BUFFER, vboUi); glBufferData(GL_ARRAY_BUFFER, ui.size() * sizeof(UiVertex), ui.data(), GL_STREAM_DRAW); glDrawArrays(GL_TRIANGLES, 0, (int)ui.size()); glDisable(GL_BLEND); drawCalls++; ui.clear();
}
