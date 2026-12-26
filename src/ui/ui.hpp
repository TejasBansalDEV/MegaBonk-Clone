// Small immediate-mode toolkit: chunky buttons that work with mouse, touch, keys and gamepads.
#pragma once
#include "../gfx/renderer.hpp"

constexpr uint32_t INK = 0x2b2140, CREAM = 0xfff4df, YELLOW = 0xffd23f, REDC = 0xd8343c, TEAL = 0x36b3ae, PURPLE = 0x8d55d6, SAND = 0xe6d0a4;
enum class Btn { YELLOW, CREAM, RED, TEAL, DARK, PICKED };
struct UiInput { Vec2 mouse; bool useMouse = false, press = false, held = false, accept = false; int navX = 0, navY = 0; };

class Ui {
public:
    void begin(Renderer& r, const UiInput& in, float dt); void end();
    void screen(int id) { if (id != scr) { scr = id; focus = 0; prev.clear(); age = 0; } } // resets focus when the page changes
    bool button(float x, float y, float w, float h, const std::string& label, Btn style = Btn::CREAM, float size = 24, int icon = -1);
    bool cell(float x, float y, float w, float h, int icon, bool picked, const std::string& label = "", Color swatch = {0, 0, 0, 0}); // square picker tile
    float slider(float x, float y, float w, float v, const std::string& label);
    void panel(float x, float y, float w, float h); void ribbon(float cx, float y, float w, const std::string& s, float size = 26, uint32_t col = REDC);
    float keycap(float x, float y, const std::string& k, float size = 20); // returns width
    void bar(float x, float y, float w, float h, float v, Color a, Color b, float ghost = 0);
    void title(const std::string& s, float cx, float y, float size, Color c = rgb(0xffffff)); void label(const std::string& s, float x, float y, float size, Color c, Align a = LEFT, float outline = 0);
    int hot(float x, float y, float w, float h); // 0 idle, 1 hovered, 2 pressed this frame
    bool hovered = false, clicked = false; float age = 0, time = 0; Renderer* r = nullptr; UiInput in; bool mouseMode = true;
private:
    struct Box { float x, y, w, h; }; std::vector<Box> now, prev; int focus = 0, scr = -1, lastHover = -1, hoverNow = -1; float grow[64] = {};
};
std::string commas(double v); std::string clockText(float s);
