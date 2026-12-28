#include "Game.h"

using Layout::World_Y;
using Layout::Horizon;


// ----------------------------------------------------------------------------
//  The first sortie is by day, the second at dusk, the third at night ..
//
void Game::setTimeOfDay(uint8_t sortie) {

    pal::init(sortie <= 1 ? Palettes::Day : sortie == 2 ? Palettes::Dusk : Palettes::Night);
    pal::setCycling(false);

}


// ----------------------------------------------------------------------------
//  Everything. The game steps once every two frames: the first of them is
//  drawn with the helicopter, and so the view, half way there.
//
void Game::render(bool halfWay) {

    const Helicopter &heli = this->heli;
    const int16_t cam = halfWay ? (heli.xPrev + heli.xPos) / 2 : heli.xPos;
    const int16_t yPos = halfWay ? (heli.yPrev + heli.yPos) / 2 : heli.yPos;
    const int8_t back = halfWay ? 1 : 0;        // what moves is drawn half a step back too

    this->render_Land(cam);


    // Base, and its flag ..

    if (cam > -158 && cam < 105) {

        PD::drawBitmap(cam + 26, Horizon - 19, Images::Base);
        PD::drawBitmap(cam + 26 + 74, Horizon - 19, Images::Flag[(PC::frameCount / 6) % 4]);

    }


    // Dormitories, on fire if open ..

    for (const Dormitory &dormitory : this->dormitories) {

        const bool open = (dormitory.state == DormitoryState::Open);
        this->render_Sprite(cam, dormitory.xPos, -15, 40, open ? Images::Barracks_Open : Images::Barracks_Shut);

        if (open) {
            const uint8_t flame = (PC::frameCount / 5) % 3;
            this->render_Sprite(cam, dormitory.xPos, -14, 35, Images::Fire[flame]);
            this->render_Sprite(cam, dormitory.xPos, 7, 34, Images::Fire[(flame + 1) % 3]);
        }

    }

    this->render_Fence(cam, FENCE_RIGHT_POS, 0, 3);
    this->render_Fence(cam, FENCE_LEFT_POS, 0, 3);
    this->render_Hostages(cam);


    // Tanks ..

    for (const Tank &tank : this->tanks) {

        if (tank.state == TankState::Dead) continue;

        const int16_t x = tank.xPos - (tank.state == TankState::Move_Left ? back : tank.state == TankState::Move_Right ? -back : 0);
        const uint8_t turret = static_cast<uint8_t>(tank.turretDirection);

        this->render_Sprite(cam, x, -15, 47, Images::Tank[tank.track ? 0 : 1]);
        // The turret stands on the hull, however tall its picture.
        const uint8_t *image = Images::Tank_Turret[turret > 2 ? 4 - turret : turret];
        this->render_Sprite(cam, x, -15, 56 - gfx_sprite4H(image), image, turret < 2);

    }


    // Helicopter ..

    if (heli.countDown < HELICOPTER_COUNT_DOWN_MID || heli.countDown >= HELICOPTER_END_OF_GAME_START) {

        this->render_Shadow(yPos);
        this->render_Helicopter(45, yPos + World_Y, heli.stance);

    }


    // Jet and missile, and a warning at the edge while the jet is out of sight ..

    if (this->jet.active) {

        const int16_t x = this->jet.xPos - (back * this->jet.direction * JET_SPEED / 2);
        this->render_Sprite(cam, x, -12, this->jet.yPos - 4, Images::Jet, this->jet.direction < 0);

        if (absT(x - cam) > 76 && !this->jet.fired && (PC::frameCount / 6) % 2 == 0) {
            PD::drawBitmap(x > cam ? 2 : GFX_W - 11, this->jet.yPos + World_Y - 3, Images::Warning);
        }

    }

    if (this->missile.active) {
        this->render_Sprite(cam, this->missile.xPos - (back * this->missile.direction * MISSILE_SPEED / 2), -4, this->missile.yPos - 1,
                            Images::Missile[(PC::frameCount / 2) % 2], this->missile.direction < 0);
    }


    // Bullets ..

    auto drawBullet = [&](const Bullet &bullet, uint8_t colour) {

        if (!bullet.isActive()) return;
        const int16_t x = cam - (bullet.xPos + (back * bullet.xDelta / 2)) + 64 - 1;
        gfx_fillRect(x, bullet.yPos + World_Y, 2, 2, colour);
        gfx_pixel(x + (bullet.xDelta < 0 ? 2 : -1), bullet.yPos + World_Y, Colour::Orange);

    };

    for (const Bullet &bullet : this->playerBullets) drawBullet(bullet, Colour::Yellow);
    for (const Bullet &bullet : this->tankBullets) drawBullet(bullet, Colour::Red);


    // Explosions and particles ..

    for (const Explosion &e : this->explosions) {

        if (e.frame == 0) continue;
        const uint8_t *image = e.large ? Images::Blast[3 - (e.frame - 1) / 2] : Images::Spark[1 - (e.frame - 1) / 2];
        this->render_Sprite(cam, e.xPos, -(gfx_sprite4W(image) / 2), e.yPos - gfx_sprite4H(image) / 2, image);

    }

    for (const Particle &p : this->particleList) {

        if (p.life == 0) continue;
        const uint8_t size = p.colour == Colour::Slate ? 2 : 1;
        gfx_fillRect(cam - (p.x >> 4) + 64, (p.y >> 4) + World_Y, size, size, p.colour == Colour::Yellow && p.life < 6 ? Colour::Red : p.colour);

    }

    this->render_Fence(cam, FENCE_RIGHT_POS, 3, 5);
    this->render_Fence(cam, FENCE_LEFT_POS, 3, 5);

    if (this->shake > 0 && !this->paused) gfx_scroll(0, GFX_H, (this->shake & 1) ? 1 : -1, (this->shake & 2) ? this->shake / 5 : -(this->shake / 5));

    this->render_Hud();

}


// ----------------------------------------------------------------------------
//  The sky: four colours, each dithered into the next all the way down. A
//  colour is pure at its stop; between two stops, the further down a row is
//  the more of its pixels are the lower colour, spread by an 8 x 8 Bayer
//  matrix. The pattern repeats every 8 pixels, which is one word of the
//  framebuffer, so a row is the same word 16 times.
//
static void render_Sky() {

    static const uint8_t stops[] = { 16, 46, 74, 98 };

    static const uint8_t bayer[8][8] = {
        {  0, 32,  8, 40,  2, 34, 10, 42 },
        { 48, 16, 56, 24, 50, 18, 58, 26 },
        { 12, 44,  4, 36, 14, 46,  6, 38 },
        { 60, 28, 52, 20, 62, 30, 54, 22 },
        {  3, 35, 11, 43,  1, 33,  9, 41 },
        { 51, 19, 59, 27, 49, 17, 57, 25 },
        { 15, 47,  7, 39, 13, 45,  5, 37 },
        { 63, 31, 55, 23, 61, 29, 53, 21 },
    };

    uint32_t *out = reinterpret_cast<uint32_t *>(gfx_fb);
    uint8_t band = 0;

    for (uint8_t y = 0; y < Horizon; y++) {

        while (band < 3 && y >= stops[band + 1]) band++;

        // How much of the next colour, 0 to 64: none above the first stop or below the last.

        const uint8_t mix = (y <= stops[0] || band == 3) ? 0 : ((y - stops[band]) * 64) / (stops[band + 1] - stops[band]);
        uint32_t word = 0;

        for (uint8_t x = 0; x < 8; x++) {
            word |= static_cast<uint32_t>(Colour::Sky_Top + band + (mix > bayer[y & 7][x] ? 1 : 0)) << (x * 4);
        }

        for (uint8_t i = 0; i < GFX_FB_STRIDE / 4; i++) *out++ = word;

    }

}


// ----------------------------------------------------------------------------
//  The sky, the hills and the ground. x grows to the left, so they go right as
//  it does: the far hills at 1/8 of the speed, the near ones at 1/3.
//
void Game::render_Land(int16_t cam) {

    render_Sky();

    const bool night = pal::rgb444(Colour::Sky_Top) == Palettes::Night[Colour::Sky_Top];
    const bool day = pal::rgb444(Colour::Sky_Top) == Palettes::Day[Colour::Sky_Top];

    if (day) {

        for (uint8_t i = 0; i < 3; i++) {
            static const uint8_t rows[] = { 18, 34, 52 };
            const int16_t x = ((cam / (6 - i)) + (i * 67) + 320) % 160;
            PD::drawBitmap(x - 30, rows[i], Images::Cloud);
        }

    }
    else {

        uint16_t star = 0x2D35;                                             // the same stars every frame

        for (uint8_t i = 0; i < (night ? 34 : 12); i++) {
            star = star * 25173 + 13849;
            const bool twinkle = ((PC::frameCount / 16) + i) % 11 == 0;
            gfx_pixel((star >> 8) & 127, Layout::Hud_Height + ((star & 0xFF) % (night ? 70 : 28)), twinkle ? Colour::Slate : Colour::White);
        }

        if (night) PD::drawBitmap(98, 16, Images::Moon);

    }

    // C's remainder of a negative number is negative: 512 keeps these above 0.

    const int16_t far = ((cam / 8) + 512) % GFX_W;
    const int16_t near = ((cam / 3) + 512) % GFX_W;

    PD::drawBitmap(far - GFX_W, Horizon - 24, Images::Hills_Far);
    PD::drawBitmap(far, Horizon - 24, Images::Hills_Far);
    PD::drawBitmap(near - GFX_W, Horizon - 12, Images::Hills_Near);
    PD::drawBitmap(near, Horizon - 12, Images::Hills_Near);

    gfx_fillRect(0, Horizon, GFX_W, GFX_H - Horizon, Colour::Sand);
    gfx_hline(0, Horizon, GFX_W, Colour::Sand_Shade);

    // Marks on the sand, faster the nearer they are.

    for (uint8_t i = 0; i < 9; i++) {
        const int16_t scale = 10 + i * 2;                                   // 16 is the helicopter's distance
        const int16_t x = (((int32_t)cam * scale / 16) + 2560 + i * 53) % 160;
        gfx_hline(x - 10, Horizon + 2 + i * 2 + (i > 6), 2 + i / 2, Colour::Sand_Shade);
    }

    // A cactus or a rock now and then, just this side of the hills.

    const int16_t x = ((cam / 2) + 1890) % 210;
    PD::drawBitmap(x - 20, Horizon - 8, Images::Cactus);
    PD::drawBitmap(((x + 90) % 210) - 20, Horizon - 3, Images::Rock);

}


// A picture at a place in the world, if it is on the screen. offset is its left side from there.

void Game::render_Sprite(int16_t cam, int16_t xPos, int16_t offset, int16_t y, const uint8_t *image, bool flip, const uint8_t *remap) {

    const int16_t x = cam - xPos + 64 + offset;
    if (x <= -gfx_sprite4W(image) || x >= GFX_W) return;
    sprite4(image, x, y + World_Y, remap, 256, flip ? SPR_FLIP_H : 0);

}


// ----------------------------------------------------------------------------
//  A fence, five posts from the horizon to the front, each at the speed its
//  distance gives it. The nearest are drawn over the helicopter ..
//
void Game::render_Fence(int16_t cam, int16_t xPos, uint8_t from, uint8_t to) {

    static const uint8_t scales[] = { 11, 13, 16, 20, 25 };
    static const uint8_t bases[] = { 109, 112, 116, 120, 127 };

    if (absT(cam - xPos) > 120) return;

    for (uint8_t i = from; i < to; i++) {

        const uint8_t *image = Images::Fence[i];
        const int16_t x = 64 + ((cam - xPos) * scales[i] / 16);
        const int16_t top = bases[i] - gfx_sprite4H(image);

        if (i < 4) {                                                        // its wires, to the next post

            const int16_t x2 = 64 + ((cam - xPos) * scales[i + 1] / 16);
            const int16_t top2 = bases[i + 1] - gfx_sprite4H(Images::Fence[i + 1]);
            gfx_line(x, top, x2, top2, Colour::Slate);
            gfx_line(x, top + gfx_sprite4H(image) / 2, x2, top2 + gfx_sprite4H(Images::Fence[i + 1]) / 2, Colour::Slate);

        }

        PD::drawBitmap(x - gfx_sprite4W(image) / 2, top, image);

    }

}


// ----------------------------------------------------------------------------
//  Hostages, in shirts of different colours ..
//
void Game::render_Hostages(int16_t cam) {

    using namespace Colour;

    static const uint8_t shirts[4][16] = {
        { Black, White, 2, 3, 4, Orange, 6, 7, White, Slate, 10, 11, 12, 13, 14, 15 },
        { Black, White, 2, 3, 4, Orange, 6, 7, Red, Slate, 10, 11, 12, 13, 14, 15 },
        { Black, White, 2, 3, 4, Orange, 6, 7, Cyan, Black, 10, 11, 12, 13, 14, 15 },
        { Black, White, 2, 3, 4, Orange, 6, 7, Green, Black, 10, 11, 12, 13, 14, 15 },
    };

    for (uint8_t i = 0; i < NUMBER_OF_HOSTAGES; i++) {

        const Hostage &hostage = this->hostages[i];
        const uint8_t stance = static_cast<uint8_t>(hostage.stance);
        const uint8_t *image = nullptr;
        bool flip = false;

        // Comparisons, not case ranges: the board's compiler crashes on ranges of an enum class.

        if (hostage.stance == HostageStance::Dying) {
            if (hostage.countDown >= 10 || hostage.countDown % 2 != 0) image = Images::Hostage_Down;
        }
        else if (hostage.stance >= HostageStance::Running_Left_1 && hostage.stance <= HostageStance::Running_Left_4) {
            image = Images::Hostage_Run[stance - static_cast<uint8_t>(HostageStance::Running_Left_1)];
        }
        else if (hostage.stance >= HostageStance::Running_Right_1 && hostage.stance <= HostageStance::Running_Right_4) {
            image = Images::Hostage_Run[stance - static_cast<uint8_t>(HostageStance::Running_Right_1)];
            flip = true;
        }
        else if (hostage.stance == HostageStance::Waving_11 || hostage.stance == HostageStance::Waving_12) {
            image = Images::Hostage_Wave_1;
        }
        else if (hostage.stance == HostageStance::Waving_21 || hostage.stance == HostageStance::Waving_22) {
            image = Images::Hostage_Wave_2;
        }

        // A pixel or two nearer or further off, so a crowd has some depth.
        if (image != nullptr) this->render_Sprite(cam, hostage.xPos, -3, 48 + (i % 3), image, flip, shirts[i % 4]);

    }

}


void Game::render_Helicopter(int16_t x, int16_t y, HelicopterStance stance) {

    const Images::HelicopterImage &image = Images::Helicopter[static_cast<uint8_t>(absHelicopterStance(stance)) - 1];
    const bool flip = static_cast<int8_t>(stance) < 0;

    PD::drawBitmap(x, y, image.body, flip);
    PD::drawBitmap(x, y, image.rotor[PC::frameCount % 4], flip);

}

void Game::render_Shadow(int16_t yPos) {

    const int16_t half = 14 - ((HELICOPTER_MINIMUM_HEIGHT - yPos) / 9);     // smaller the higher it is
    gfx_hline(64 - half + 2, Horizon + 9, half * 2 - 4, Colour::Sand_Shade);
    gfx_hline(64 - half, Horizon + 10, half * 2, Colour::Sand_Shade);
    gfx_hline(64 - half + 2, Horizon + 11, half * 2 - 4, Colour::Sand_Shade);

}


// ----------------------------------------------------------------------------
//  Along the top: the dead, those aboard, those safe, the helicopters left (the
//  one flying goes yellow then red as it is hit), and the radar ..
//
void Game::render_Hud() {

    gfx_fillRect(0, 0, GFX_W, Layout::Hud_Height, Colour::Black);

    this->render_Counter(1, Images::Icon_Dead, this->dead);
    this->render_Counter(18, Images::Icon_Aboard, this->inHelicopter);
    this->render_Counter(35, Images::Icon_Safe, this->safe);

    // The armour left: three bars, and under them the helicopters.

    const uint8_t left = HELICOPTER_BULLET_NUMBER_OF_HITS - this->heli.hits;
    const uint8_t colour = left == 3 ? Colour::Green : left == 2 ? Colour::Yellow : Colour::Red;

    for (uint8_t i = 0; i < 3; i++) {
        gfx_fillRect(54 + (i * 7), 2, 5, 2, i < left ? colour : Colour::Slate);
        gfx_fillRect(56 + (i * 7), 6, 2, 2, i <= NUMBER_OF_SORTIES - this->sortieNumber ? Colour::White : Colour::Slate);
    }

    this->render_Radar();

}

void Game::render_Counter(int16_t x, const uint8_t *icon, uint8_t value) {

    const char digits[] = { (char)('0' + value / 10), (char)('0' + value % 10), 0 };
    PD::drawBitmap(x, 2, icon);
    text35(x + 7, 2, digits, Colour::White);

}

void Game::render_Radar() {

    using namespace Layout;

    gfx_fillRect(Radar_X, 1, Radar_Width, 7, Colour::Green_Dark);

    auto place = [](int16_t xPos) -> int16_t { return Radar_X + Radar_Width - 4 - (xPos / Radar_Scale); };

    gfx_fillRect(place(0) - 1, 5, 4, 2, Colour::White);                     // the base

    for (const Dormitory &d : this->dormitories) gfx_fillRect(place(d.xPos) - 1, 5, 3, 2, d.state == DormitoryState::Open ? Colour::Orange : Colour::Sand);
    for (const Tank &t : this->tanks) if (t.state != TankState::Dead) gfx_pixel(place(t.xPos), 7, Colour::Red);

    if (this->jet.active && (PC::frameCount / 4) % 2 == 0) {
        const int16_t x = place(this->jet.xPos);
        if (x >= Radar_X && x < Radar_X + Radar_Width - 1) gfx_hline(x, 2, 2, Colour::Red);
    }

    const int16_t y = 1 + ((this->heli.yPos - HELICOPTER_MAXIMUM_HEIGHT) * 5 / (HELICOPTER_MINIMUM_HEIGHT - HELICOPTER_MAXIMUM_HEIGHT));
    gfx_fillRect(place(this->heli.xPos), y, 2, 2, (PC::frameCount / 8) % 2 ? Colour::White : Colour::Yellow);

}
