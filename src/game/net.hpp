// Snapshots for online duels: one cat's computer runs the fight, the other mirrors it.
#pragma once
#include "game.hpp"
#include <cstring>
#include <type_traits>

namespace net {
constexpr uint32_t MAGIC = 0x4d424b31;
struct Out { std::vector<uint8_t> d; template <class T> void put(const T& v) { static_assert(std::is_trivially_copyable_v<T>); size_t n = d.size(); d.resize(n + sizeof(T)); std::memcpy(d.data() + n, &v, sizeof(T)); } template <class T> void list(const std::vector<T>& v, size_t cap) { uint16_t n = (uint16_t)std::min(v.size(), cap); put(n); for (int i = 0; i < n; i++) put(v[i]); } };
struct In { const std::vector<uint8_t>& d; size_t at = 0; bool ok = true; template <class T> void get(T& v) { if (at + sizeof(T) > d.size()) { ok = false; return; } std::memcpy(&v, d.data() + at, sizeof(T)); at += sizeof(T); } template <class T> void list(std::vector<T>& v, size_t cap) { uint16_t n = 0; get(n); if (n > cap || at + n * sizeof(T) > d.size()) { ok = false; return; } v.resize(n); for (auto& x : v) get(x); } };

inline std::vector<uint8_t> packState(const Game& g, const std::vector<Event>& ev) {
    Out o; o.put(MAGIC); o.put((uint8_t)1); o.put(g.phase); o.put(g.phaseT); o.put(g.time); o.put(g.slowmo); o.put(g.round); o.put(g.roundWinner); for (auto& p : g.players) o.put(p); o.list(g.shots, 60); o.list(g.pickups, 20); o.list(ev, 80); return o.d;
}
inline bool unpackState(Game& g, const std::vector<uint8_t>& d, std::vector<Event>& ev) {
    In i{d}; uint32_t m = 0; uint8_t k = 0; i.get(m); i.get(k); if (m != MAGIC || k != 1) return false; Game n; n.phase = g.phase; i.get(n.phase); i.get(n.phaseT); i.get(n.time); i.get(n.slowmo); i.get(n.round); i.get(n.roundWinner); for (auto& p : n.players) i.get(p); std::vector<Event> e; i.list(n.shots, 60); i.list(n.pickups, 20); i.list(e, 80); if (!i.ok || i.at != d.size()) return false;
    auto sane = [](Vec3 v) { return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z) && std::fabs(v.x) + std::fabs(v.y) + std::fabs(v.z) < 1e4f; }; for (auto& p : n.players) if (!sane(p.pos) || !sane(p.vel)) return false; for (auto& s : n.shots) if (!sane(s.pos)) return false; for (auto& q : n.pickups) if (!sane(q.pos) || q.kind > Item::COIN) return false; if (n.phase > Phase::MATCH_END || n.roundWinner < -1 || n.roundWinner > 1) return false;
    g.phase = n.phase; g.phaseT = n.phaseT; g.time = n.time; g.slowmo = n.slowmo; g.round = n.round; g.roundWinner = n.roundWinner; for (int k = 0; k < 2; k++) g.players[k] = n.players[k]; g.shots = std::move(n.shots); g.pickups = std::move(n.pickups); for (auto& x : e) if (sane(x.pos)) ev.push_back(x); return true;
}
struct Hello { uint32_t magic = MAGIC; uint8_t kind = 0; Avatar look; }; struct Keys { uint32_t magic = MAGIC; uint8_t kind = 2; Input in; };
template <class T> std::vector<uint8_t> packMsg(const T& v) { Out o; o.put(v); return o.d; }
template <class T> bool unpackMsg(const std::vector<uint8_t>& d, T& v, uint8_t kind) { if (d.size() != sizeof(T)) return false; T t; std::memcpy(&t, d.data(), sizeof(T)); if (t.magic != MAGIC || t.kind != kind) return false; v = t; return true; }
}
