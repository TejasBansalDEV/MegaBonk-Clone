#include "synth.hpp"
#include "../core/math.hpp"

static const float SR = AUDIO_RATE;
struct Osc { float c = 1, s = 0, kc, ks; explicit Osc(float hz, float ph = 0) { set(hz); c = std::cos(ph); s = std::sin(ph); } void set(float hz) { float a = TAU * hz / SR; kc = std::cos(a); ks = std::sin(a); } float next() { float nc = c * kc - s * ks; s = c * ks + s * kc; c = nc; return s; } };
struct Svf { float lp = 0, bp = 0; float run(float in, float hz, float q, int mode) { float f = 2 * std::sin(PI * std::min(hz, SR * .22f) / SR); float d = std::min(1 / q, (2 / f - f * .5f) * .85f); float hp = in - lp - bp * d; bp += f * hp; lp += f * bp; return mode == 0 ? lp : mode == 1 ? bp * d : hp; } }; // modes: low, band, high
static float midi(float n) { return 440 * std::pow(2.f, (n - 69) / 12); }
static Rng nz(99); static float white() { return nz.f() * 2 - 1; }

template <class F> static std::vector<float> make(float sec, F f) { std::vector<float> o((size_t)(sec * SR)); for (size_t i = 0; i < o.size(); i++) { float t = i / SR; o[i] = f(t) * std::min(1.f, t * 400) * std::min(1.f, (sec - t) * 90); } return o; }
static void norm(std::vector<float>& v, float peak) { float m = 1e-6f; for (float x : v) m = std::max(m, std::fabs(x)); for (float& x : v) x *= peak / m; }
static void add(std::vector<float>& o, const std::vector<float>& v, float at, float g) { size_t s = (size_t)(at * SR); if (o.size() < s + v.size()) o.resize(s + v.size()); for (size_t i = 0; i < v.size(); i++) o[s + i] += v[i] * g; }
static std::vector<float> bell(float hz, float sec, float bright = .35f) { Osc a(hz), b(hz * 2.76f), c(hz * 5.4f); return make(sec, [&](float t) { return a.next() * std::exp(-t * 5 / sec) + b.next() * bright * std::exp(-t * 11 / sec) + c.next() * bright * .4f * std::exp(-t * 22 / sec); }); }

// A cat voice: a buzzy source through two moving formants. The pitch curve decides the mood.
static std::vector<float> voice(float sec, std::vector<Vec2> pitch, std::vector<Vec2> open, float rasp, float vib = 0) {
    auto curve = [](const std::vector<Vec2>& c, float x) { for (size_t i = 1; i < c.size(); i++) if (x <= c[i].x) return lerp(c[i - 1].y, c[i].y, easeInOut((x - c[i - 1].x) / (c[i].x - c[i - 1].x))); return c.back().y; };
    float ph = 0; Svf f1, f2, f3; auto v = make(sec, [&](float t) { float x = t / sec, hz = curve(pitch, x) * (1 + vib * std::sin(t * 38)), o = curve(open, x); ph = fract(ph + hz / SR); float src = (ph < .5f ? 4 * ph - 1 : 3 - 4 * ph) * .5f + (2 * ph - 1) * .5f + white() * rasp; float y = f1.run(src, 420 + 620 * o, 5, 1) * 1.0f + f2.run(src, 950 + 1350 * o, 7, 1) * (.35f + .6f * o) + f3.run(src, 3100, 6, 1) * .18f * o; return y * (.25f + .75f * o) * bump(clampf(x * .94f + .05f, 0, 1)); }); return v;
}
static std::vector<float> yap(float hz, float sec) { float ph = 0; Svf a, b; return make(sec, [&](float t) { float x = t / sec; ph = fract(ph + hz * (1 + .9f * bump(sat(x * 1.6f))) * (1 - .35f * x) / SR); float s = (2 * ph - 1) + white() * .45f; return (a.run(s, 750, 3.5f, 1) + b.run(s, 1550, 5, 1) * .7f) * std::exp(-x * 4.2f); }); }
static std::vector<float> vacuum(float sec, float lo, float hi, float up, float down) { float p1 = 0, p2 = 0; Svf f, g; return make(sec, [&](float t) { float k = smooth(0, up, t) * (1 - smooth(sec - down, sec, t)), hz = lerp(lo, hi, k); p1 = fract(p1 + hz / SR); p2 = fract(p2 + hz * 1.503f / SR); float s = (2 * p1 - 1) * .5f + (2 * p2 - 1) * .3f + f.run(white(), 700 + 1700 * k, 1.3f, 1) * 1.5f; return g.run(s, 500 + 2300 * k, 1, 0) * (.2f + .8f * k); }); }
static std::vector<float> noiseSweep(float sec, float a, float b, float q, float curve = 1) { Svf f; return make(sec, [&](float t) { float x = t / sec; return f.run(white(), lerp(a, b, std::pow(x, curve)), q, 1) * bump(x); }); }
static std::vector<float> thump(float hz, float sec, float drop = 2.2f, float click = .3f) { float ph = 0; return make(sec, [&](float t) { float x = t / sec; ph += TAU * hz * (1 + drop * std::exp(-x * 14)) / SR; return std::sin(ph) * std::exp(-x * 5) + white() * click * std::exp(-t * 130); }); }
static std::vector<float> chirp(float a, float b, float sec, float decay = 4) { float ph = 0; return make(sec, [&](float t) { float x = t / sec; ph += TAU * lerp(a, b, x) / SR; return (std::sin(ph) + .25f * std::sin(ph * 2)) * std::exp(-x * decay); }); }
static std::vector<float> arp(std::vector<int> n, float step, float len, float bright = .35f) { std::vector<float> o; for (size_t i = 0; i < n.size(); i++) add(o, bell(midi((float)n[i]), len, bright), i * step, 1); return o; }

std::vector<float> renderSfx(int id) {
    std::vector<float> o; float pk = .6f; nz = Rng(100 + id);
    switch (id) {
    case S_SWING: o = noiseSweep(.20f, 700, 2600, 2.2f); pk = .30f; break;
    case S_HIT: o = thump(170, .13f, 2, .7f); add(o, noiseSweep(.06f, 2600, 1200, 2), 0, .5f); pk = .42f; break;
    case S_CRIT: o = thump(150, .2f, 3, .8f); add(o, bell(1568, .35f), 0, .5f); pk = .52f; break;
    case S_KILL: o = chirp(520, 130, .22f, 2.6f); add(o, noiseSweep(.22f, 2400, 400, 1.4f), .01f, 1.1f); add(o, thump(90, .16f), .02f, .5f); pk = .42f; break;
    case S_HURT: o = voice(.30f, {{0, 620}, {.25f, 940}, {1, 520}}, {{0, .5f}, {.3f, 1}, {1, .2f}}, .12f, .04f); pk = .55f; break;
    case S_JUMP: o = chirp(300, 640, .14f, 2.4f); pk = .24f; break;
    case S_LAND: o = thump(85, .14f, 1.2f, .35f); pk = .30f; break;
    case S_SLIDE: o = noiseSweep(.42f, 2300, 700, 1.3f, .6f); pk = .34f; break;
    case S_XP: o = bell(1318, .16f, .25f); pk = .22f; break;
    case S_HEAL: o = arp({72, 76, 79, 84}, .06f, .4f, .2f); add(o, chirp(300, 700, .12f, 1), 0, .4f); add(o, chirp(340, 760, .12f, 1), .13f, .4f); pk = .45f; break;
    case S_POWER: o = arp({69, 74, 76, 81, 86}, .055f, .5f); pk = .5f; break;
    case S_LEVEL: o = arp({65, 69, 72, 77, 81, 84}, .075f, .8f, .3f); add(o, arp({53, 60}, .22f, 1.0f, .1f), 0, .7f); pk = .55f; break;
    case S_CHEST: o = noiseSweep(.25f, 300, 700, 9); add(o, arp({72, 77, 81, 84, 89, 93}, .06f, .7f), .22f, .8f); pk = .5f; break;
    case S_SPECIAL: o = noiseSweep(.8f, 300, 4200, 1.6f, 1.5f); add(o, arp({62, 69, 74, 81, 86}, .07f, .9f, .6f), .1f, .5f); add(o, voice(.5f, {{0, 500}, {.4f, 860}, {1, 760}}, {{0, .3f}, {.4f, 1}, {1, .6f}}, .1f), .05f, .9f); pk = .62f; break;
    case S_YARN: o = chirp(240, 480, .12f, 1.5f); pk = .26f; break;
    case S_FISH: { Osc w(17); float ph = 0; o = make(.24f, [&](float t) { ph += TAU * (420 + 190 * w.next()) / SR; return std::sin(ph) * std::exp(-t * 9); }); pk = .26f; } break;
    case S_HORK: o = voice(.20f, {{0, 150}, {1, 210}}, {{0, .2f}, {1, .6f}}, .9f, .2f); add(o, voice(.26f, {{0, 230}, {.4f, 340}, {1, 150}}, {{0, .4f}, {.5f, .9f}, {1, .1f}}, .8f, .15f), .17f, 1.3f); pk = .36f; break;
    case S_PURR: { Svf f; o = make(.9f, [&](float t) { float g = std::pow(std::fabs(std::sin(t * 27 * PI)), 2.5f); return f.run(white() * g + std::sin(t * TAU * 62) * .6f * g, 260, 1.4f, 0) * bump(t / .9f); }); add(o, thump(60, .5f, 1.2f, 0), 0, .7f); pk = .6f; } break;
    case S_SPLASH: o = noiseSweep(.32f, 3200, 900, 1.2f, .5f); add(o, chirp(700, 1500, .09f, 1), .05f, .3f); add(o, chirp(900, 1900, .08f, 1), .13f, .25f); pk = .32f; break;
    case S_BOUNCE: { float ph = 0; o = make(.42f, [&](float t) { ph += TAU * (170 + 260 * (t / .42f) + 60 * std::sin(t * 80) * std::exp(-t * 6)) / SR; return (std::sin(ph) + .4f * std::sin(ph * 3)) * std::exp(-t * 6); }); pk = .5f; } break;
    case S_BOOM: o = thump(58, .4f, 2.4f, .5f); add(o, noiseSweep(.4f, 900, 200, .9f, .5f), 0, 1); pk = .55f; break;
    case S_POP: o = make(.12f, [&](float t) { return white() * std::exp(-t * 60) + std::sin(t * TAU * 900 * (1 - t * 4)) * std::exp(-t * 40); }); pk = .5f; break;
    case S_BARK: o = yap(330, .15f); add(o, yap(300, .19f), .17f, 1.1f); pk = .5f; break;
    case S_ROAR: o = vacuum(1.5f, 45, 165, .5f, .8f); pk = .55f; break;
    case S_WAVE: for (int i = 0; i < 3; i++) { static const int N[] = {60, 65, 72}; float hz = midi(N[i]); Osc a(hz), b(hz * 2), c(hz * 3); add(o, make(i == 2 ? .75f : .2f, [&](float t) { return (a.next() + b.next() * .5f + c.next() * .3f) * (i == 2 ? std::exp(-t * 3) : 1.f) * .7f; }), i * .17f, 1); } pk = .4f; break;
    case S_SPOOK: o = voice(.62f, {{0, 520}, {.18f, 1350}, {.6f, 1180}, {1, 620}}, {{0, .4f}, {.2f, 1}, {.7f, 1}, {1, .2f}}, .35f, .09f); pk = .72f; break;
    case S_KO: o = chirp(900, 180, .55f, 1.1f); add(o, thump(80, .3f, 1.6f, .5f), .5f, 1.2f); add(o, arp({81, 86, 79}, .13f, .4f), .62f, .35f); pk = .5f; break;
    case S_REVIVE: o = arp({60, 64, 67, 72, 76, 79, 84}, .05f, .9f, .15f); add(o, voice(.4f, {{0, 560}, {.5f, 820}, {1, 700}}, {{0, .2f}, {.4f, 1}, {1, .3f}}, .06f), .25f, .7f); pk = .5f; break;
    case S_WIN: o = arp({65, 69, 72, 77}, .13f, .5f, .3f); add(o, arp({77, 81, 84}, .0f, 1.6f, .3f), .55f, .9f); add(o, arp({53}, 0, 1.6f, .1f), .55f, 1); pk = .55f; break;
    case S_LOSE: o = arp({72, 69, 65, 60}, .26f, .9f, .12f); pk = .45f; break;
    case S_WHOOSH: o = noiseSweep(.34f, 500, 2400, 1.6f); pk = .34f; break;
    case S_STOMP: o = thump(48, .5f, 2.6f, .6f); add(o, noiseSweep(.3f, 500, 150, .9f), 0, .7f); pk = .72f; break;
    case S_BLOCK: o = bell(1174, .7f, .8f); add(o, bell(1760, .6f, .5f), .02f, .5f); pk = .48f; break;
    case S_COUNT: o = bell(660, .3f, .2f); pk = .5f; break; case S_GO: o = arp({76, 81}, .06f, .6f, .3f); add(o, voice(.4f, {{0, 540}, {.4f, 900}, {1, 640}}, {{0, .3f}, {.4f, 1}, {1, .3f}}, .08f), 0, .9f); pk = .6f; break;
    case S_SUCK: o = vacuum(2.9f, 60, 230, .4f, .5f); pk = .42f; break;
    case S_CLICK: o = chirp(760, 1050, .07f, 2); pk = .3f; break; case S_HOVER: o = chirp(900, 980, .035f, 2); pk = .11f; break;
    case S_MEOW: o = voice(.52f, {{0, 470}, {.35f, 760}, {.7f, 690}, {1, 430}}, {{0, .05f}, {.35f, 1}, {.7f, .75f}, {1, .05f}}, .05f, .012f); pk = .55f; break;
    case S_CARD: o = arp({72, 79, 84}, .05f, .45f); pk = .42f; break;
    default: break;
    }
    if (o.empty()) o.assign(64, 0); norm(o, pk); return o;
}

// ---- Music -----------------------------------------------------------------
struct Mix { std::vector<float> l, r; Mix(float sec) : l((size_t)(sec * SR)), r(l.size()) {}
    void put(const std::vector<float>& v, float at, float g, float pan) { size_t s = (size_t)(at * SR), n = l.size(); float gl = g * std::sqrt(.5f - pan * .5f), gr = g * std::sqrt(.5f + pan * .5f); for (size_t i = 0; i < v.size(); i++) { size_t k = (s + i) % n; l[k] += v[i] * gl; r[k] += v[i] * gr; } } // wraps, so tails carry over the loop point
    Track done(float peak) { float m = 1e-6f; for (size_t i = 0; i < l.size(); i++) m = std::max(m, std::max(std::fabs(l[i]), std::fabs(r[i]))); for (size_t i = 0; i < l.size(); i++) { l[i] = std::tanh(l[i] / m * 1.35f) * peak; r[i] = std::tanh(r[i] / m * 1.35f) * peak; } return {std::move(l), std::move(r)}; } };
static std::vector<float> kalimba(float n, float sec) { float hz = midi(n); Osc a(hz), b(hz * 3.0f), c(hz * 6.2f); return make(sec, [&](float t) { return a.next() * std::exp(-t * 4.2f) + .22f * b.next() * std::exp(-t * 13) + .08f * c.next() * std::exp(-t * 40); }); }
static std::vector<float> epiano(float n, float sec) { float hz = midi(n); Osc a(hz), b(hz * 2), c(hz * 1.003f), tr(4.6f); return make(sec, [&](float t) { return (a.next() + .6f * c.next() + .25f * b.next() * std::exp(-t * 5)) * std::exp(-t * 1.5f) * (1 + .13f * tr.next()) * std::min(1.f, t * 60); }); }
static std::vector<float> bassNote(float n, float sec) { float hz = midi(n); Osc a(hz), b(hz * 2), c(hz * 3); return make(sec, [&](float t) { return (a.next() + .35f * b.next() * std::exp(-t * 6) + .12f * c.next() * std::exp(-t * 12)) * std::exp(-t * 2.4f); }); }
static std::vector<float> whistle(float n, float sec) { float hz = midi(n), ph = 0; Svf f; return make(sec, [&](float t) { ph += TAU * hz * (1 + .007f * std::sin(t * 34) * smooth(.12f, .4f, t)) / SR; return (std::sin(ph) + .08f * std::sin(ph * 2) + f.run(white(), hz, 9, 1) * .25f) * std::min(1.f, t * 22) * std::min(1.f, (sec - t) * 12); }); }
static std::vector<float> pizz(float n, float sec) { float hz = midi(n); Osc a(hz), b(hz * 2), c(hz * 3); return make(sec, [&](float t) { return (a.next() + .5f * b.next() + .3f * c.next()) * std::exp(-t * 13); }); }
static std::vector<float> brass(float n, float sec) { float hz = midi(n), ph = 0; Svf f; return make(sec, [&](float t) { ph = fract(ph + hz / SR); return f.run(2 * ph - 1, 260 + 1500 * std::exp(-t * 7) + hz, 1.1f, 0) * std::exp(-t * 3.2f) * std::min(1.f, t * 70); }); }
static std::vector<float> hat(float sec, float dec) { Svf f; return make(sec, [&](float t) { return f.run(white(), 5200, .8f, 2) * std::exp(-t * dec); }); }
static std::vector<float> snare(float sec) { Svf f; return make(sec, [&](float t) { return f.run(white(), 1900, .7f, 1) * std::exp(-t * 19) + .5f * std::sin(t * TAU * 190) * std::exp(-t * 28); }); }

static const float BPM = 100, BEAT = 60 / BPM; static const int BARS = 16;
static float at(int bar, float eighth) { int e = (int)eighth; float sw = (e & 1) ? .15f * BEAT : 0; return (bar * 4 + eighth * .5f) * BEAT + sw; } // swung eighths
static const int CH[BARS][4] = {{53, 57, 60, 64}, {50, 57, 60, 65}, {46, 53, 58, 62}, {48, 55, 58, 64}, {53, 57, 60, 64}, {45, 55, 60, 64}, {46, 53, 58, 62}, {48, 55, 60, 65}, {46, 53, 57, 62}, {48, 55, 60, 64}, {45, 52, 55, 60}, {50, 53, 57, 60}, {43, 53, 58, 62}, {48, 52, 58, 62}, {53, 57, 60, 64}, {48, 55, 58, 64}};

Track renderCozy() {
    nz = Rng(5); Mix m(BARS * 4 * BEAT); static const int MEL[BARS][8] = {{72, 0, 69, 0, 72, 74, 0, 72}, {69, 0, 65, 0, 69, 0, 0, 0}, {70, 0, 74, 0, 77, 74, 0, 70}, {72, 0, 0, 67, 0, 69, 70, 0}, {72, 0, 69, 0, 72, 77, 0, 76}, {76, 0, 72, 0, 69, 0, 0, 72}, {74, 0, 70, 74, 0, 72, 0, 69}, {67, 0, 69, 0, 67, 0, 0, 0}, {74, 0, 77, 0, 81, 0, 79, 77}, {76, 0, 79, 0, 0, 72, 0, 0}, {72, 0, 76, 0, 79, 0, 77, 76}, {74, 0, 77, 0, 0, 69, 0, 0}, {70, 0, 74, 0, 79, 0, 77, 74}, {76, 0, 74, 0, 72, 0, 70, 0}, {69, 0, 72, 0, 77, 0, 0, 0}, {0, 0, 72, 0, 74, 76, 0, 0}};
    for (int b = 0; b < BARS; b++) {
        for (int k = 1; k < 4; k++) { m.put(epiano((float)CH[b][k] + (CH[b][k] < 55 ? 12 : 0), 1.6f), at(b, 0) + k * .012f, .16f, -.25f + k * .1f); m.put(epiano((float)CH[b][k] + (CH[b][k] < 55 ? 12 : 0), .9f), at(b, 5), .10f, .2f); }
        float root = CH[b][0] - 12.f; if (root < 34) root += 12; m.put(bassNote(root, .8f), at(b, 0), .42f, 0); m.put(bassNote(root + 7, .4f), at(b, 3), .26f, 0); m.put(bassNote(root + 12, .5f), at(b, 4), .30f, 0); m.put(bassNote(root + 7, .4f), at(b, 6), .24f, 0);
        for (int e = 0; e < 8; e++) if (MEL[b][e]) { if (b < 8) { m.put(kalimba((float)MEL[b][e], 1.3f), at(b, (float)e), .38f, .12f); if (e == 0) m.put(kalimba(MEL[b][e] - 12.f, 1.2f), at(b, (float)e), .14f, -.3f); } else { int hold = 1; while (e + hold < 8 && !MEL[b][e + hold] && hold < 3) hold++; m.put(whistle((float)MEL[b][e], hold * BEAT * .5f * .95f + .05f), at(b, (float)e), .17f, .05f); m.put(kalimba((float)MEL[b][e], 1.0f), at(b, (float)e), .15f, -.25f); } }
        for (int e = 0; e < 8; e++) m.put(hat(.06f, e & 1 ? 90.f : 60.f), at(b, (float)e), e & 1 ? .030f : .045f, .35f); if (b % 4 == 3) m.put(kalimba(CH[b][3] + 24.f, 1), at(b, 7), .10f, .5f);
    }
    return m.done(.62f);
}
Track renderDrums() {
    nz = Rng(6); Mix m(BARS * 4 * BEAT); auto K = thump(52, .28f, 2.2f, .25f), S = snare(.2f), H = hat(.07f, 70), O = hat(.2f, 16);
    for (int b = 0; b < BARS; b++) { m.put(K, at(b, 0), .8f, 0); m.put(K, at(b, 4), .7f, 0); if (b & 1) m.put(K, at(b, 3), .5f, 0); m.put(K, at(b, 7), .35f, 0); m.put(S, at(b, 2), .55f, .05f); m.put(S, at(b, 6), .6f, .05f); if (b % 4 == 3) { m.put(S, at(b, 7), .4f, -.1f); m.put(S, at(b, 7.5f), .45f, .1f); } for (int e = 0; e < 8; e++) m.put(e == 7 ? O : H, at(b, (float)e), e & 1 ? .16f : .24f, .3f);
        for (int e = 0; e < 8; e++) { static const int P[8] = {1, 2, 3, 2, 1, 3, 2, 3}; m.put(pizz(CH[b][P[e]] + 12.f, .3f), at(b, (float)e), .20f, e & 1 ? .45f : -.45f); } }
    return m.done(.52f);
}
Track renderBoss() { // tubas, tiptoeing strings, one very proud pug
    nz = Rng(7); const float bt = 60 / 142.f; const int bars = 16; Mix m(bars * 4 * bt); static const int R[8] = {38, 38, 34, 33, 38, 41, 43, 45}; static const int TOP[8][8] = {{74, 0, 77, 0, 74, 0, 81, 80}, {81, 0, 77, 0, 74, 0, 0, 0}, {74, 0, 77, 0, 82, 0, 81, 79}, {76, 0, 73, 0, 69, 0, 73, 76}, {74, 0, 77, 0, 74, 0, 81, 80}, {81, 0, 84, 0, 81, 77, 0, 0}, {82, 0, 81, 79, 0, 77, 76, 74}, {73, 0, 76, 0, 81, 0, 0, 0}}; static const int Q[8][3] = {{62, 65, 69}, {62, 65, 69}, {58, 62, 65}, {57, 61, 64}, {62, 65, 69}, {60, 65, 69}, {58, 62, 67}, {57, 61, 64}};
    auto K = thump(50, .3f, 2.4f, .3f), S = snare(.18f), T = thump(74, .5f, .5f, .1f), H = hat(.05f, 80);
    for (int b = 0; b < bars; b++) { int c = b & 7; auto t = [&](float e) { return (b * 4 + e * .5f) * bt; }; float r = (float)R[c]; for (int e : {0, 1, 3, 4, 6}) m.put(brass(r + (e == 4 ? 12 : e == 6 ? 7 : 0), .42f), t((float)e), .50f, -.08f); for (int k = 0; k < 3; k++) { m.put(brass((float)Q[c][k], .24f), t(2), .16f, .3f); m.put(brass((float)Q[c][k], .24f), t(5), .16f, .3f); }
        for (int e = 0; e < 8; e++) { if (TOP[c][e]) { m.put(pizz((float)TOP[c][e], .4f), t((float)e), .36f, .1f); m.put(pizz(TOP[c][e] - 12.f, .35f), t((float)e), .24f, -.35f); if (b >= 8) m.put(whistle((float)TOP[c][e], bt * .46f), t((float)e), .12f, .25f); } m.put(H, t((float)e), e & 1 ? .16f : .1f, .4f); }
        m.put(K, t(0), .8f, 0); m.put(K, t(4), .7f, 0); m.put(K, t(3), .4f, 0); m.put(S, t(2), .5f, 0); m.put(S, t(6), .55f, 0); if (c == 3 || c == 7) for (int e = 0; e < 4; e++) m.put(T, t(6 + e * .5f), .35f + e * .1f, -.2f); }
    return m.done(.60f);
}
