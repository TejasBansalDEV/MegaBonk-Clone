// The thin layer between the game and the browser: input, sound output,
// saved settings, full screen and a direct line to a friend for online duels.
#pragma once
#include "../core/math.hpp"
#include <string>
#include <vector>

struct Pad { bool on = false; Vec2 move, look; bool jump = false, slide = false, special = false, attack = false, start = false, accept = false, back = false; int navX = 0, navY = 0; };
struct Finger { long id; Vec2 start, pos, last; float age = 0; bool fresh = true, gone = false; int job = 0; }; // job: 0 free, 1 stick, 2 look, 3 button

namespace web {
void init(); void startFrame();
void endFrame();                                     // forget one-frame presses
bool down(const char* code); bool hit(const char* code); bool anyKey();
extern Vec2 mouse, mouseDelta; extern bool mouseDown, mouseHit, locked, usedMouse, usedTouch, blurred; extern float wheel;
extern std::vector<Finger> fingers;
Pad pad(int i); int padCount();
void lockPointer(bool on); void fullscreen(); bool isFullscreen();
Vec2 windowSize(); float pixelRatio(); void setCanvas(int w, int h);
std::string load(); void save(const std::string& s);

void loadSound(int id, const std::vector<float>& pcm, int rate); void playSound(int id, float vol, float rate, float pan);
void loadMusic(int id, const std::vector<float>& l, const std::vector<float>& r, int rate); void musicVolume(int id, float v);

bool netAvailable(); void netOpen(bool host); void netClose(); int netState(); // 0 idle, 1 connecting, 2 connected, 3 lost
void netSend(const std::vector<uint8_t>& d); bool netReceive(std::vector<uint8_t>& d); bool netInvited();
}
