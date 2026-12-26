// Every sound in the game is computed here at start-up. No audio files.
#pragma once
#include <vector>
constexpr int AUDIO_RATE = 24000;
enum Sfx { S_SWING, S_HIT, S_CRIT, S_KILL, S_HURT, S_JUMP, S_LAND, S_SLIDE, S_XP, S_HEAL, S_POWER, S_LEVEL, S_CHEST, S_SPECIAL, S_YARN, S_FISH, S_HORK, S_PURR, S_SPLASH, S_BOUNCE, S_BOOM, S_POP, S_BARK, S_ROAR, S_WAVE, S_SPOOK, S_KO, S_REVIVE, S_WIN, S_LOSE, S_WHOOSH, S_STOMP, S_BLOCK, S_COUNT, S_GO, S_SUCK, S_CLICK, S_HOVER, S_MEOW, S_CARD, S_TOTAL };
std::vector<float> renderSfx(int id);
struct Track { std::vector<float> l, r; };
Track renderCozy(); Track renderDrums(); Track renderBoss(); // the first two loop in step, so drums can fade in over the tune
