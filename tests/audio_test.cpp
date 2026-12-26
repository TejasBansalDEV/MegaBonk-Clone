// Renders every sound and checks levels: nothing silent, nothing clipped, no NaNs, loops line up.
#include "../src/audio/synth.hpp"
#include <chrono>
#include <cmath>
#include <cstdio>
int main() {
    int bad = 0; auto t0 = std::chrono::steady_clock::now(); auto stat = [&](const char* n, int id, const std::vector<float>& v, float lo) { float pk = 0; double e = 0; bool nan = false; for (float x : v) { nan |= !std::isfinite(x); pk = std::fmax(pk, std::fabs(x)); e += x * x; } float rms = std::sqrt(e / v.size()); bool ok = !nan && pk <= .95f && rms > lo && v.size() > 600; if (!ok) bad++; std::printf("%s%s %d: %.2fs peak %.2f rms %.3f\n", ok ? "" : "BAD ", n, id, v.size() / (float)AUDIO_RATE, pk, rms); };
    for (int i = 0; i < S_TOTAL; i++) stat("sfx", i, renderSfx(i), .008f);
    Track a = renderCozy(), b = renderDrums(), c = renderBoss(); stat("cozy L", 0, a.l, .04f); stat("cozy R", 0, a.r, .04f); stat("drums", 1, b.l, .03f); stat("boss", 2, c.l, .05f); if (a.l.size() != b.l.size()) { bad++; std::printf("BAD loop lengths differ\n"); }
    std::printf("%d bad, %.0f ms\n", bad, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count()); return bad != 0;
}
