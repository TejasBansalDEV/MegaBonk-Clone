// Glue: which screen is showing, who controls which cat, where the camera is.
#pragma once
#include "../art/fx.hpp"
#include "../art/scenery.hpp"
#include "../audio/synth.hpp"
#include "../game/net.hpp"
#include "../platform/web.hpp"
#include "../ui/ui.hpp"

constexpr int IW = 2; // first weapon icon
enum class Screen { LOADING, TITLE, SETUP, DUEL, AVATAR, SETTINGS, ONLINE, PLAY };
enum Icon { I_FACE1 = 0, I_FACE2, I_WEAPON = 2, I_PASSIVE = 10, I_HAT = 20, I_BLADE = 28, I_COAT = 34, I_HEART = 42, I_STAR, I_PAW, I_BOT, I_FISH, I_CHEST, I_KING, I_COIN, I_CUKE, I_CROWN, I_YARNS };

struct Settings { float music = .7f, sound = .8f, sens = .5f; int shake = 1, numbers = 1, quality = 0, best = 0, bestDuel = 0, seen = 0; Difficulty diff = Difficulty::COZY; Avatar look[2] = {{0, 0, 0, 0}, {1, 0, 1, 1}}; };

class App {
public:
    void boot(); void frame();
    Renderer r; Game game; Fx fx; Settings set; Screen screen = Screen::LOADING;
#ifdef MEOW_DEV
    float devSpeed = 1; bool pilot = false; int devSize = 0;
#endif
private:
    bool broken = false; CatRig cats; FoeArt foes; Scenery scenery; World worlds[2]; Ui ui; Rng rng{4242};
    int loadStep = 0, shownWorld = -1; double last = 0; float t = 0, dt = 0, screenT = 0;
    Ribbon tails[2][2], cape[3]; CatSmooth ease[2]; CatPoints pts[2]; MeshId laserIcon = 0, purrIcon = 0;
    bool paused = false, noLock = false; float lockAsk = 0, lockHint = 0; int pauseTab = 0; bool navHeld = false, acceptHeld = false, backHeld = false, startHeld = false; float navRepeat = 0;
    float camYaw = 0, camPitch = .36f, camDist = 8.6f, lookIdle = 9, fov = 1.02f; Vec3 camAt, camEye; bool camSnap = true; float hurtFlash = 0, hpGhost[2] = {1, 1}, bossGhost = 1; Vec2 cursor{550, 300};
    int players = 1, editing = 0; bool vsCpu = false; float catSpin = 0; int buzz = 0;
    float bannerT = 9; std::string banner, bannerSub; float cardsT = 0; int xpRun = 0; float xpRunT = 0; float restartHold = 0; int tut = 0; float tutT = 0, tutDone = 0, slidTime = 0, movedTime = 0; bool newBest = false; std::string toast; float toastT = 9, netQuiet = 0; float endT = 0;
    int level = 0, fw = 0, fh = 0, slowFrames = 0, okFrames = 0; float avgMs = 16, musicMix[3] = {}, sndT[S_TOTAL] = {}, duck = 0;
    int net = 0; std::vector<Event> netEvents; float netT = 0, netWait = 0; Vec3 netErr[2]; Input remote; bool netReady = false; Avatar remoteLook; float remotePress = 0;
    long stickFinger = -1; Vec2 stick, stickAt; Input touchIn;

    void load(); void go(Screen s); void startGame(Mode m, int n, bool cpu); void quitToTitle(); void restart(); void makeIcons(); void faces();
    void sizeCanvas(); void readInput(Input in[2]); UiInput uiInput(); void touchControls(); bool mouseLook() const;
    void hear(const Event& e); void sfx(int id, Vec3 p, float vol = 1, float rate = 1); void click(int id, float rate = 1); void music();
    void step(const Input in[2]); void netStep(const Input& me); void camera(View& v); void drawWorld(View& v); void drawMenuScene(View& v); void quality();
    void title(); void setup(); void duelSetup(); void avatar(); void settings(bool inPause); void online(); void hud(); void playerPanel(int i, float x, float y, bool flip); void duelHud(); void cardsUi(); void pauseUi(); void endUi(); void tutorial(); void topButtons(); void markers(); void controlsStrip(float y, float a); void keyCards(bool two, bool bonk); void cursorUi(); void logo(float cx, float y, float s); bool backButton(); void saveSettings(); void loadSettings();
    Icon weaponIcon(int w) const { return (Icon)(I_WEAPON + w); }
    friend struct Dev;
};
