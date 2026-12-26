// Small math toolkit shared by the simulation, the art code and the renderer.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

constexpr float PI = 3.14159265358979f;
constexpr float TAU = 6.28318530717959f;

inline float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
inline float sat(float v) { return clampf(v, 0.f, 1.f); }
inline float lerp(float a, float b, float t) { return a + (b - a) * t; }
inline float smooth(float a, float b, float v) { float t = sat((v - a) / (b - a)); return t * t * (3 - 2 * t); }
inline float easeOut(float t) { t = 1 - sat(t); return 1 - t * t * t; }
inline float easeIn(float t) { t = sat(t); return t * t * t; }
inline float easeInOut(float t) { t = sat(t); return t * t * (3 - 2 * t); }
inline float easeBack(float t) { t = sat(t) - 1; return 1 + 2.70158f * t * t * t + 1.70158f * t * t; }
// Frame-rate independent smoothing: how far to move toward a goal this step.
inline float damp(float rate, float dt) { return 1 - std::exp(-rate * dt); }
inline float wrapPi(float a) { while (a > PI) a -= TAU; while (a < -PI) a += TAU; return a; }
inline float lerpAngle(float a, float b, float t) { return a + wrapPi(b - a) * t; }
inline float fract(float v) { return v - std::floor(v); }
// A 0..1 bump that rises and falls once while t goes 0..1.
inline float bump(float t) { return t <= 0 || t >= 1 ? 0.f : std::sin(t * PI); }

struct Vec2 {
    float x = 0, y = 0;
    Vec2 operator+(Vec2 o) const { return {x + o.x, y + o.y}; }
    Vec2 operator-(Vec2 o) const { return {x - o.x, y - o.y}; }
    Vec2 operator*(float s) const { return {x * s, y * s}; }
};
inline float length(Vec2 v) { return std::sqrt(v.x * v.x + v.y * v.y); }

struct Vec3 {
    float x = 0, y = 0, z = 0;
    Vec3 operator+(Vec3 o) const { return {x + o.x, y + o.y, z + o.z}; }
    Vec3 operator-(Vec3 o) const { return {x - o.x, y - o.y, z - o.z}; }
    Vec3 operator*(float s) const { return {x * s, y * s, z * s}; }
    Vec3 operator*(Vec3 o) const { return {x * o.x, y * o.y, z * o.z}; }
    Vec3 operator/(float s) const { return *this * (1 / s); }
    Vec3 operator-() const { return {-x, -y, -z}; }
    Vec3& operator+=(Vec3 o) { x += o.x; y += o.y; z += o.z; return *this; }
    Vec3& operator-=(Vec3 o) { x -= o.x; y -= o.y; z -= o.z; return *this; }
    Vec3& operator*=(float s) { x *= s; y *= s; z *= s; return *this; }
};
inline float dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec3 cross(Vec3 a, Vec3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(Vec3 v) { return std::sqrt(dot(v, v)); }
inline float lengthXZ(Vec3 v) { return std::sqrt(v.x * v.x + v.z * v.z); }
inline float distXZ(Vec3 a, Vec3 b) { return lengthXZ(a - b); }
inline Vec3 normalize(Vec3 v) { float l = length(v); return l > 1e-6f ? v * (1 / l) : Vec3{0, 0, 0}; }
inline Vec3 flat(Vec3 v) { return {v.x, 0, v.z}; }
inline Vec3 lerp(Vec3 a, Vec3 b, float t) { return a + (b - a) * t; }
// Characters face +Z at yaw 0.
inline Vec3 dirFromYaw(float yaw) { return {std::sin(yaw), 0, std::cos(yaw)}; }
inline float yawFromDir(Vec3 d) { return std::atan2(d.x, d.z); }

struct Color {
    float r = 1, g = 1, b = 1, a = 1;
    Color operator*(float s) const { return {r * s, g * s, b * s, a}; }
    Color alpha(float na) const { return {r, g, b, na}; }
};
inline Color rgb(uint32_t h, float a = 1) { return {((h >> 16) & 255) / 255.f, ((h >> 8) & 255) / 255.f, (h & 255) / 255.f, a}; }
inline Color mix(Color a, Color b, float t) { return {lerp(a.r, b.r, t), lerp(a.g, b.g, t), lerp(a.b, b.b, t), lerp(a.a, b.a, t)}; }

struct Quat {
    float x = 0, y = 0, z = 0, w = 1;
    Quat operator*(Quat o) const {
        return {w * o.x + x * o.w + y * o.z - z * o.y, w * o.y - x * o.z + y * o.w + z * o.x,
                w * o.z + x * o.y - y * o.x + z * o.w, w * o.w - x * o.x - y * o.y - z * o.z};
    }
};
inline Quat axisAngle(Vec3 a, float ang) { float s = std::sin(ang * .5f); return {a.x * s, a.y * s, a.z * s, std::cos(ang * .5f)}; }
// Rotation order: Y (turn), then X (pitch), then Z (roll) applied to the child.
inline Quat euler(float x, float y, float z) { return axisAngle({0, 1, 0}, y) * axisAngle({1, 0, 0}, x) * axisAngle({0, 0, 1}, z); }
inline Quat nlerp(Quat a, Quat b, float t) {
    float d = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w, s = d < 0 ? -1.f : 1.f;
    Quat q{lerp(a.x, b.x * s, t), lerp(a.y, b.y * s, t), lerp(a.z, b.z * s, t), lerp(a.w, b.w * s, t)};
    float l = 1 / std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    return {q.x * l, q.y * l, q.z * l, q.w * l};
}

// Affine transform: 3x3 basis in columns plus a translation.
struct Xf {
    Vec3 x{1, 0, 0}, y{0, 1, 0}, z{0, 0, 1}, t{0, 0, 0};
    Vec3 dir(Vec3 v) const { return x * v.x + y * v.y + z * v.z; }
    Vec3 pt(Vec3 v) const { return dir(v) + t; }
    Xf operator*(const Xf& o) const { return {dir(o.x), dir(o.y), dir(o.z), pt(o.t)}; }
    Xf scaled(Vec3 s) const { return {x * s.x, y * s.y, z * s.z, t}; }
    Xf scaled(float s) const { return {x * s, y * s, z * s, t}; }
};
inline Xf xfMove(Vec3 t) { Xf m; m.t = t; return m; }
inline Xf xfQuat(Quat q, Vec3 t = {}) {
    float xx = q.x * q.x, yy = q.y * q.y, zz = q.z * q.z, xy = q.x * q.y, xz = q.x * q.z, yz = q.y * q.z, wx = q.w * q.x, wy = q.w * q.y, wz = q.w * q.z;
    return {{1 - 2 * (yy + zz), 2 * (xy + wz), 2 * (xz - wy)}, {2 * (xy - wz), 1 - 2 * (xx + zz), 2 * (yz + wx)}, {2 * (xz + wy), 2 * (yz - wx), 1 - 2 * (xx + yy)}, t};
}
inline Xf xfEuler(float x, float y, float z, Vec3 t = {}) { return xfQuat(euler(x, y, z), t); }
inline Xf xfYaw(float yaw, Vec3 t = {}) { return xfEuler(0, yaw, 0, t); }
inline Xf xfScale(Vec3 s) { return Xf{}.scaled(s); }
// Basis whose +Z points along d.
inline Xf xfLook(Vec3 d, Vec3 t, Vec3 up = {0, 1, 0}) {
    Vec3 z = normalize(d); if (std::fabs(dot(z, up)) > .99f) up = {1, 0, 0};
    Vec3 x = normalize(cross(up, z)); return {x, cross(z, x), z, t};
}

struct Mat4 {
    float m[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
    Mat4 operator*(const Mat4& o) const {
        Mat4 r;
        for (int c = 0; c < 4; c++) for (int i = 0; i < 4; i++) {
            float s = 0; for (int k = 0; k < 4; k++) s += m[k * 4 + i] * o.m[c * 4 + k];
            r.m[c * 4 + i] = s;
        }
        return r;
    }
};
inline Mat4 perspective(float fovy, float aspect, float n, float f) {
    Mat4 r; float t = 1 / std::tan(fovy / 2);
    float v[16] = {t / aspect, 0, 0, 0, 0, t, 0, 0, 0, 0, (f + n) / (n - f), -1, 0, 0, 2 * f * n / (n - f), 0};
    std::memcpy(r.m, v, sizeof v); return r;
}
inline Mat4 ortho(float w, float h, float n, float f) {
    Mat4 r; float v[16] = {2 / w, 0, 0, 0, 0, 2 / h, 0, 0, 0, 0, -2 / (f - n), 0, 0, 0, -(f + n) / (f - n), 1};
    std::memcpy(r.m, v, sizeof v); return r;
}
inline Mat4 lookAt(Vec3 e, Vec3 c, Vec3 up = {0, 1, 0}) {
    Vec3 f = normalize(c - e), s = normalize(cross(f, up)), u = cross(s, f);
    Mat4 r; float v[16] = {s.x, u.x, -f.x, 0, s.y, u.y, -f.y, 0, s.z, u.z, -f.z, 0, -dot(s, e), -dot(u, e), dot(f, e), 1};
    std::memcpy(r.m, v, sizeof v); return r;
}

struct Rng {
    uint32_t s = 0x9e3779b9;
    explicit Rng(uint32_t seed = 1) : s(seed * 2654435761u + 0x9e3779b9u) { if (!s) s = 1; }
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float f() { return (next() >> 8) * (1.f / 16777216.f); }
    float range(float a, float b) { return a + (b - a) * f(); }
    int i(int n) { return n <= 0 ? 0 : (int)(next() % (uint32_t)n); }
    bool chance(float p) { return f() < p; }
};

inline float hash2(int x, int y) {
    uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u; h = (h ^ (h >> 13)) * 1274126177u;
    return ((h ^ (h >> 16)) & 0xffffff) / 16777216.f;
}
inline float noise2(float x, float y) {
    int xi = (int)std::floor(x), yi = (int)std::floor(y); float u = x - xi, v = y - yi;
    u = u * u * (3 - 2 * u); v = v * v * (3 - 2 * v);
    return lerp(lerp(hash2(xi, yi), hash2(xi + 1, yi), u), lerp(hash2(xi, yi + 1), hash2(xi + 1, yi + 1), u), v);
}
inline float noise3(Vec3 p) { // cheap 3D value noise built from two 2D slices
    int zi = (int)std::floor(p.z); float w = p.z - zi; w = w * w * (3 - 2 * w);
    return lerp(noise2(p.x + zi * 37.1f, p.y + zi * 17.7f), noise2(p.x + (zi + 1) * 37.1f, p.y + (zi + 1) * 17.7f), w);
}
