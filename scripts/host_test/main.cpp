// Plays Choplifter on this computer (not the board): an autopilot that presses
// the game's own buttons, through:
//   - the splash, the title, its menu and the sound setting;
//   - a flight out to the open barracks, a landing, a load of hostages and home;
//   - barracks shot open, a tank destroyed, a hostage landed on, pause;
//   - a jet dodged and one shot down, the crash and three hits that end a
//     sortie, all three sorties, the end and the best score saved;
//   - or, given a seed and a number, that many games of random buttons, with the
//     counts checked every frame.
// It saves a frame of each step to shots/*.ppm (run.sh), and stops on any
// undefined behaviour (UBSan), a sprite or colour out of place, or no progress.
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string>
#include <set>
#include "CHGame.h"
#define private public                     // the harness looks at the game's state
#include "src/Game.h"
#undef private

HostChGame chgame;
alignas(4) uint8_t gfx_fb[GFX_FB_STRIDE * GFX_H];
int audio::sfxCount = 0, audio::melodies = 0; bool audio::music_ = false, audio::on_ = true;
int save::stores = 0; uint8_t save::data[save::MAX_DATA]; bool save::have = false;
const uint16_t *pal::current = nullptr;
uint32_t micros() { static uint32_t t = 12345; return t += 25013; }

Game game;
GameCookie cookie;

// --- the framebuffer --------------------------------------------------------------

void gfx_pixel(int x, int y, uint8_t c) {
    if (c > 15) { fprintf(stderr, "bad colour %d\n", c); abort(); }
    if (c == 15) { fprintf(stderr, "drew the clear colour (15) at %d, %d\n", x, y); abort(); }
    if (x < 0 || y < 0 || x >= GFX_W || y >= GFX_H) return;
    uint8_t &b = gfx_fb[y * GFX_FB_STRIDE + x / 2];
    b = (x & 1) ? (b & 0x0F) | (c << 4) : (b & 0xF0) | c;
}
static uint8_t px(int x, int y) { uint8_t b = gfx_fb[y * GFX_FB_STRIDE + x / 2]; return (x & 1) ? b >> 4 : b & 15; }
void remapRect(int x, int y, int w, int h, const uint8_t *remap) {
    for (int j = y; j < y + h; j++) for (int i = x; i < x + w; i++)
        if (i >= 0 && j >= 0 && i < GFX_W && j < GFX_H) gfx_pixel(i, j, remap[px(i, j)]);
}
void gfx_clear(uint8_t c) { memset(gfx_fb, c | (c << 4), sizeof gfx_fb); }
void gfx_hline(int x, int y, int w, uint8_t c) { for (int i = 0; i < w; i++) gfx_pixel(x + i, y, c); }
void gfx_vline(int x, int y, int h, uint8_t c) { for (int i = 0; i < h; i++) gfx_pixel(x, y + i, c); }
void gfx_fillRect(int x, int y, int w, int h, uint8_t c) { for (int j = 0; j < h; j++) gfx_hline(x, y + j, w, c); }
void sprite4(const uint8_t *spr, int x, int y, const uint8_t *remap, int, uint8_t flip) {
    if (!spr) { fprintf(stderr, "drew a null sprite at %d, %d\n", x, y); abort(); }
    int w = spr[0], h = spr[1]; const uint8_t *p = spr + 2;
    for (int r = 0; r < h; r++) {
        int runs = *p++, col = 0;
        for (int k = 0; k < runs; k++) {
            uint8_t b = *p++; int len = (b >> 4) + 1, c = b & 15;
            if (c != 15) for (int i = 0; i < len; i++) {
                int xx = (flip & SPR_FLIP_H) ? x + w - 1 - (col + i) : x + col + i;
                gfx_pixel(xx, y + r, remap ? remap[c] : c);
            }
            col += len;
        }
        if (col > w) { fprintf(stderr, "sprite row %d is %d wide, not %d\n", r, col, w); abort(); }
    }
}

// CHGame's 3 x 5 font (Draw.cpp).
static const uint8_t F35[][3] = {
    {0x00,0x17,0x00},{0x03,0x00,0x03},{0x1F,0x0A,0x1F},{0x12,0x1F,0x09},{0x19,0x04,0x13},{0x0A,0x15,0x1A},{0x00,0x03,0x00},{0x00,0x0E,0x11},
    {0x11,0x0E,0x00},{0x0A,0x04,0x0A},{0x04,0x0E,0x04},{0x20,0x10,0x00},{0x04,0x04,0x04},{0x00,0x10,0x00},{0x18,0x06,0x01},{0x1F,0x11,0x1F},
    {0x12,0x1F,0x10},{0x1D,0x15,0x17},{0x11,0x15,0x1F},{0x07,0x04,0x1F},{0x17,0x15,0x1D},{0x1F,0x15,0x1D},{0x01,0x01,0x1F},{0x1F,0x15,0x1F},
    {0x17,0x15,0x1F},{0x0A,0x00,0x00},{0x20,0x1A,0x00},{0x04,0x0A,0x11},{0x0A,0x0A,0x0A},{0x11,0x0A,0x04},{0x02,0x29,0x06},{0x00,0x00,0x00},
    {0x1F,0x05,0x1F},{0x1F,0x15,0x1B},{0x1F,0x11,0x11},{0x1F,0x11,0x0E},{0x1F,0x15,0x11},{0x1F,0x05,0x01},{0x1F,0x11,0x1D},{0x1F,0x04,0x1F},
    {0x00,0x1F,0x00},{0x10,0x10,0x1F},{0x1F,0x04,0x1B},{0x1F,0x10,0x10},{0x1F,0x06,0x1F},{0x1F,0x01,0x1F},{0x1F,0x11,0x1F},{0x1F,0x05,0x07},
    {0x1F,0x31,0x1F},{0x1F,0x05,0x1B},{0x17,0x15,0x1D},{0x01,0x1F,0x01},{0x1F,0x10,0x1F},{0x0F,0x10,0x0F},{0x1F,0x0C,0x1F},{0x1B,0x04,0x1B},
    {0x07,0x1C,0x07},{0x19,0x15,0x13},
};
int text35(int x, int y, const char *s, uint8_t c) {
    int x0 = x;
    for (; *s; s++) {
        char ch = *s;
        if (ch >= 'a' && ch <= 'z') ch -= 32;
        if (ch >= '!' && ch <= 'Z')
            for (int i = 0; i < 3; i++) for (int r = 0; r < 6; r++) if (F35[ch - '!'][i] >> r & 1) gfx_pixel(x + i, y + r, c);
        x += 4;
    }
    return x - x0;
}
const uint8_t *glyph35(char ch) { return ch >= '!' && ch <= 'Z' ? F35[ch - '!'] : nullptr; }
int text35Width(const char *s) { int w = strlen(s) * 4; return w ? w - 1 : 0; }

void gfx_line(int x0, int y0, int x1, int y1, uint8_t c) {
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1, dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1, e = dx + dy;
    for (;;) {
        gfx_pixel(x0, y0, c);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * e;
        if (e2 >= dy) { e += dy; x0 += sx; }
        if (e2 <= dx) { e += dx; y0 += sy; }
    }
}
void gfx_scroll(int y, int h, int dx, int dy, int) {
    static uint8_t was[GFX_FB_STRIDE * GFX_H]; memcpy(was, gfx_fb, sizeof was);
    for (int j = y; j < y + h; j++) for (int i = 0; i < GFX_W; i++) {
        int a = i - dx, b = j - dy;
        if (a < 0 || a >= GFX_W || b < y || b >= y + h) continue;
        uint8_t v = was[b * GFX_FB_STRIDE + a / 2]; gfx_pixel(i, j, (a & 1) ? v >> 4 : v & 15);
    }
}
void panel(int x, int y, int w, int h, uint8_t, uint8_t fill, uint8_t edge) {
    gfx_fillRect(x + 1, y, w - 2, h, edge); gfx_fillRect(x, y + 1, w, h - 2, edge); gfx_fillRect(x + 1, y + 1, w - 2, h - 2, fill);
}
int text35s(int x, int y, const char *s, uint8_t c, uint8_t shade) { text35(x + 1, y + 1, s, shade); return text35(x, y, s, c); }
void text35x2s(int x, int y, const char *s, uint8_t c, uint8_t shade) {
    for (int pass = 0; pass < 2; pass++) for (int k = 0; s[k]; k++) {
        const uint8_t *g = glyph35(s[k]); if (!g) continue;
        for (int i = 0; i < 3; i++) for (int r = 0; r < 6; r++) if (g[i] >> r & 1) gfx_fillRect(x + k * 8 + i * 2 + 1 - pass, y + r * 2 + 1 - pass, 2, 2, pass ? c : shade);
    }
}
int fx::isin(int a) { return (int)lround(sin((a & 255) * M_PI / 128) * 256); }

static std::set<std::string> taken;
static void shot(const std::string &name) {
    if (!taken.insert(name).second) return;
    std::string path = "shots/" + name + ".ppm";
    FILE *f = fopen(path.c_str(), "wb"); fprintf(f, "P6 128 128 255\n");
    for (int y = 0; y < 128; y++) for (int x = 0; x < 128; x++) {
        uint16_t c = pal::current[px(x, y)];
        uint8_t rgb[3] = { (uint8_t)((c >> 8 & 15) * 17), (uint8_t)((c >> 4 & 15) * 17), (uint8_t)((c & 15) * 17) };
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
    printf("  frame %6u  %s\n", chgame.frameCount, name.c_str());
}

// --- the autopilot ------------------------------------------------------------------

#define CHECK(c) do { if (!(c)) { shot("FAILED"); printf("FAILED line %d: %s (state %d, x %d, y %d, stance %d, dead %d, safe %d, aboard %d)\n", __LINE__, #c, \
    (int)game.gameState, game.heli.xPos, game.heli.yPos, (int)game.heli.stance, game.dead, game.safe, game.inHelicopter); exit(1); } } while (0)

static void checkState() {
    int d = 0, s = 0, in = 0;
    for (auto &h : game.hostages) {
        d += h.stance == HostageStance::Dead || h.stance == HostageStance::Dying;
        s += h.stance == HostageStance::Safe; in += h.stance == HostageStance::In_Helicopter;
        CHECK(h.xPos > -60 && h.xPos < 2300);
    }
    if (game.gameState != GameStateType::PlayGame) return;
    CHECK(d == game.dead && s == game.safe && in == game.inHelicopter);
    CHECK(in <= HELICOPTER_HOSTAGE_CAPACITY && d + s + in <= NUMBER_OF_HOSTAGES);
    CHECK(game.heli.yPos >= HELICOPTER_MAXIMUM_HEIGHT && game.heli.yPos <= HELICOPTER_MINIMUM_HEIGHT);
    CHECK(game.heli.xPos >= HELICOPTER_FAR_RIGHT_POS && game.heli.xPos <= HELICOPTER_FAR_LEFT_POS);
}

static bool peace = true;                  // the tanks hold their fire, and no jets come of themselves

static void frame(uint8_t buttons = 0) {
    if (peace) { for (auto &b : game.tankBullets) b.stop(); }
    chgame.now = buttons;
    chgame.frameCount++;
    game.loop();
    cookie.flush();
    if (game.gameState != GameStateType::SplashScreen && game.gameState != GameStateType::TitleScreen) checkState();
}
static void wait(int n, uint8_t b = 0) { while (n-- > 0) frame(b); }
static void tap(uint8_t b) { frame(b); frame(); frame(); }

// Fly to x, at a height, and stop there.
static void flyTo(int x, int y = 10) {
    for (int i = 0; i < 6000; i++) {
        int d = x - game.heli.xPos, stop = game.heli.xDelta * -14;
        if (abs(d) < 10 && game.heli.xDelta == 0) return;
        uint8_t b = game.heli.yPos > y ? UP_BUTTON : 0;
        if (d - stop > 2 && d > 2) b |= LEFT_BUTTON; else if (d - stop < -2 && d < -2) b |= RIGHT_BUTTON;
        frame(b);
    }
    CHECK(!"arrived");
}
static void land() { for (int i = 0; i < 1000 && game.heli.yPos < HELICOPTER_MINIMUM_HEIGHT; i++) frame(); CHECK(game.heli.yPos == HELICOPTER_MINIMUM_HEIGHT); wait(30); }

static void start(int level) {
    CHECK(game.gameState == GameStateType::TitleScreen);
    while (game.menu != level) tap(DOWN_BUTTON);
    tap(A_BUTTON); CHECK(game.gameState == GameStateType::Sortie);
}

static void randomGames(int seed, int count);

int main(int argc, char **argv) {
    pal::init(Palettes::Splash);
    cookie.load();
    game.setup(&cookie);

    if (argc > 2) { wait(2); tap(A_BUTTON); randomGames(atoi(argv[1]), atoi(argv[2])); return 0; }

    wait(30); shot("01_Splash"); tap(A_BUTTON);
    CHECK(game.gameState == GameStateType::TitleScreen);
    wait(103); shot("02_Title");
    tap(UP_BUTTON); CHECK(cookie.sound); tap(A_BUTTON); CHECK(!cookie.sound); shot("03_Sound_Off"); tap(RIGHT_BUTTON); CHECK(cookie.sound);

    // EASY: out to the first barracks and home with a load.
    start(0); wait(5); shot("10_First_Sortie"); tap(A_BUTTON); CHECK(game.gameState == GameStateType::PlayGame);
    wait(20); shot("11_On_The_Pad");
    wait(60, UP_BUTTON); shot("12_Up"); CHECK(game.heli.yPos <= HELICOPTER_MAXIMUM_HEIGHT + 2);
    tap(START_BUTTON); CHECK(game.paused); shot("13_Pause"); { int s = game.steps; wait(10); CHECK(game.steps == s); } tap(A_BUTTON); CHECK(!game.paused);
    flyTo(100); wait(12, LEFT_BUTTON | UP_BUTTON); shot("14_Fence"); flyTo(184, -10); shot("14_Fence_2");
    flyTo(300, 0); shot("15_Tank_Country"); wait(30, LEFT_BUTTON | UP_BUTTON); shot("15_Leaning"); flyTo(445, 0); land(); shot("16_Landed");
    for (int i = 0; i < 6000 && game.inHelicopter < 10; i++) { if (i == 400) shot("17_Boarding"); if (i % 900 == 899) { int side = game.hostages[15].xPos; flyTo(side + 25, 20); land(); } else frame(); }
    CHECK(game.inHelicopter >= 10); shot("18_Loaded");
    int aboard = game.inHelicopter, dead = game.dead;
    flyTo(10, 0); shot("19_Home"); land();
    for (int i = 0; i < 4000 && game.safe < aboard; i++) { if (i == 200) shot("20_Unloading"); frame(); }
    CHECK(game.safe == aboard && game.dead == dead && game.inHelicopter == 0);

    // B turns it round: side, front, side.
    wait(30, UP_BUTTON);
    { std::set<int> seen; for (int i = 0; i < 60; i++) { frame((i < 30 ? B_BUTTON : 0) | (i % 4 == 0 ? UP_BUTTON : 0)); seen.insert(abs((int)game.heli.stance)); } CHECK(seen.count(10) && seen.count(8)); shot("21_Turning"); }

    // Barracks two, shot open from low down.
    flyTo(840, 0);
    for (int i = 0; i < 4000 && game.dormitories[1].state == DormitoryState::Intact; i++) {
        bool ready = game.heli.stance == HelicopterStance::Right_Level || game.heli.stance == HelicopterStance::Left_Level || game.heli.stance == HelicopterStance::Front_Level;
        if (abs(game.heli.xPos - 800) > 6 && i % 700 == 0) flyTo(800, 0);
        uint8_t b = game.heli.yPos > 5 ? UP_BUTTON : 0;
        if (ready && i % 12 == 0) b |= A_BUTTON;
        if (game.heli.stance != HelicopterStance::Front_Level && ready && i % 16 == 5) b |= B_BUTTON;
        frame(b);
        if (game.dormitories[1].numberOfHits == 3) shot("22_Bombing");
    }
    CHECK(game.dormitories[1].state == DormitoryState::Open); wait(4); shot("23_Open"); wait(120, UP_BUTTON); shot("24_Out_They_Come");

    // A tank: bullets from low down.
    { Tank &t = game.tanks[1]; t.state = TankState::Stationary; int hits = 0;
      for (int k = 0; k < 40 && t.state != TankState::Dead; k++) { game.playerBullets[0] = { t.xPos, 44, 0, 4, 40, false }; game.heli.xPos = game.heli.xPrev = t.xPos + 30; wait(6, UP_BUTTON); hits = t.numberOfHits; if (hits == 2) shot("25_Tank"); }
      CHECK(t.state == TankState::Dead && hits == TANK_BULLET_NUMBER_OF_HITS_EASY); shot("26_Tank_Destroyed"); }
    // A shot straight up goes higher than one at an angle.
    { int peak[2];
      for (int k = 0; k < 2; k++) {
        for (auto &b : game.tankBullets) b.stop();
        Tank t = game.tanks[0]; t.xPos = game.heli.xPos + 40; t.turretDirection = k ? TurretDirection::Upright : TurretDirection::Left_Mid;
        game.playGame_TankFire(t); peak[k] = 40;
        Bullet b = game.tankBullets[0];
        for (int i = 0; i < 12; i++) { b.yPos += b.yDelta; b.yDelta = calcSpeed(b.yDelta, true); peak[k] = std::min<int>(peak[k], b.yPos); }
        for (auto &b2 : game.tankBullets) b2.stop();
      }
      CHECK(peak[0] == 25 && peak[1] == 13); }


    // Landing on a hostage.
    for (int hard = 0; hard < 2; hard++) {
      cookie.level = (Level)hard; wait(60, UP_BUTTON);
      Hostage *h = nullptr; for (auto &x : game.hostages) if (x.stance >= HostageStance::Running_Left_1 && x.stance <= HostageStance::Waving_22) h = &x;
      CHECK(h); int before = game.dead;
      while (game.heli.yPos < HELICOPTER_MINIMUM_HEIGHT && game.dead == before) { h->xPos = game.heli.xPos; h->stance = HostageStance::Waving_11; h->countDown = 9; frame(); }
      CHECK((game.dead > before) == (hard == 1)); }
    { cookie.level = Level::Easy; shot("27_Squashed"); }

    // Three hits: the second sortie, at dusk.
    wait(60, UP_BUTTON);
    for (int k = 0; k < 3; k++) { game.playGame_HitHelicopter(game.heli.xPos, game.heli.yPos + 10); wait(k == 2 ? 3 : 14, UP_BUTTON); shot("28_Hit_" + std::to_string(k + 1)); }
    for (int i = 0; i < 300 && game.gameState == GameStateType::PlayGame; i++) frame();
    CHECK(game.gameState == GameStateType::Sortie && game.sortieNumber == 2 && game.heli.hits == 0); frame(); shot("30_Second_Sortie"); tap(A_BUTTON);
    flyTo(1190, 0); shot("31_Dusk");

    // A fast, steep landing.
    game.heli.stance = HelicopterStance::Left_Incline_Max; game.playerStack.clear(); game.heli.xDelta = -4; game.heli.yDelta = 4; game.heli.yPos = 30;
    for (int i = 0; i < 6; i++) frame(LEFT_BUTTON);
    CHECK(game.heli.countDown > 0); shot("32_Crash");
    for (int i = 0; i < 300 && game.gameState == GameStateType::PlayGame; i++) frame();
    CHECK(game.sortieNumber == 3); frame(); shot("33_Third_Sortie"); tap(A_BUTTON); flyTo(1200, 0); shot("34_Night");

    // A jet: its missile hits one that stays, misses one that dives, and it can be shot.
    auto sendJet = [](int dir) { game.jet = { true, false, (int8_t)dir, (int16_t)(game.heli.xPos - dir * JET_START_DISTANCE), (int16_t)(game.heli.yPos + 11) }; };
    { int hits = game.heli.hits; for (auto &t : game.tanks) t.state = TankState::Dead;
      sendJet(1); wait(10, UP_BUTTON); while ((chgame.frameCount / 6) % 2) frame(UP_BUTTON); shot("35_Warning");
      for (int i = 0; i < 90 && game.heli.hits == hits; i++) { game.heli.yPos = game.heli.yPrev = 0; game.jet.yPos = 11; frame(); if (i == 58) shot("36_Jet"); }
      CHECK(game.heli.hits == hits + 1); game.jet.active = game.missile.active = false; }
    { wait(80, UP_BUTTON); int hits = game.heli.hits; sendJet(-1); for (int i = 0; i < 400 && (game.jet.active || game.missile.active); i++) frame(); CHECK(game.heli.hits == hits && !game.jet.active); }
    { wait(80, UP_BUTTON); sendJet(1); game.playerBullets[0] = { game.jet.xPos, game.jet.yPos, 0, 0, 0, true }; game.jet.xPos = game.heli.xPos - 50; game.jet.fired = true;
      game.playerBullets[0].xPos = game.heli.xPos - 40; wait(4, UP_BUTTON); CHECK(!game.jet.active); shot("37_Jet_Shot"); }

    // The end.
    { int was = game.safe; game.playGame_CrashHelicopter(); for (int i = 0; i < 300 && game.gameState == GameStateType::PlayGame; i++) frame();
      CHECK(game.gameState == GameStateType::GameOver && cookie.best[0] == was); wait(100); shot("40_The_End");
      GameCookie again; again.load(); CHECK(again.best[0] == was); }
    tap(A_BUTTON); wait(5); shot("41_Title_Best"); CHECK(game.gameState == GameStateType::TitleScreen);

    printf("ok: the story, %u frames; %d effects, %d tunes, %d saves\n", chgame.frameCount, audio::sfxCount, audio::melodies, save::stores);
    return 0;
}

// Random play, with everything firing.
static void randomGames(int seed, int count) {
    rndSeed(seed * 7919 + 1);
    peace = false; long safe = 0, dead2 = 0; int games = 0, jets = 0; bool jet = false;
    for (; games < count; games++) {
        start(games & 1);
        for (long n = 0; game.gameState != GameStateType::GameOver; n++) {
            CHECK(n < 2000000);
            if (game.gameState == GameStateType::Sortie) { tap(A_BUTTON); continue; }
            static uint8_t held = 0;
            if (rnd(0, 20) == 0) held = (rnd(0, 256) & (A_BUTTON | B_BUTTON | LEFT_BUTTON | RIGHT_BUTTON)) | (rnd(0, 5) < 3 ? UP_BUTTON : 0);
            frame(held & (rnd(0, 4) == 0 ? ~A_BUTTON : 0xFF));
            if (game.jet.active && !jet) jets++;
            jet = game.jet.active;
            if (n % 100 == 0) CHECK(!game.playerStack.isFull());
            if (n > 60000) game.playGame_CrashHelicopter(), n = 0;
        }
        safe += game.safe; dead2 += game.dead;
        wait(40); tap(A_BUTTON);
    }

    printf("ok: seed %d, %u frames; %d random games, %ld saved, %ld lost, %d jets\n", seed, chgame.frameCount, games, safe, dead2, jets);
}
