#include <3ds.h>
#include <citro2d.h>
#include <cmath>
#include <cstdlib>

#include "audio_3ds.h"
#include "game_data.h"
#include "game_sim.h"
#include "render_3ds.h"

static constexpr const char* kSavePath = "sdmc:/3ds/neon_survivor/save.dat";
static constexpr int kStickDeadzone = 15;
static constexpr float kStickMax = 154.0f;

static void readInput(ns::InputState& in, bool prevTouchDown) {
    hidScanInput();
    u32 kDown = hidKeysDown();
    u32 kHeld = hidKeysHeld();

    circlePosition cpad;
    hidCircleRead(&cpad);
    float mx = (std::abs(cpad.dx) < kStickDeadzone) ? 0.0f : (static_cast<float>(cpad.dx) / kStickMax);
    float my = (std::abs(cpad.dy) < kStickDeadzone) ? 0.0f : (-static_cast<float>(cpad.dy) / kStickMax); // Y inverted on 3DS!

    if (kHeld & KEY_DLEFT)  mx -= 1.0f;
    if (kHeld & KEY_DRIGHT) mx += 1.0f;
    if (kHeld & KEY_DUP)    my -= 1.0f;
    if (kHeld & KEY_DDOWN)  my += 1.0f;

    float mLen = std::sqrt(mx * mx + my * my);
    if (mLen > 1.0f) { mx /= mLen; my /= mLen; }
    in.moveX = mx;
    in.moveY = my;

    // Right Stick (New Nintendo 3DS C-Stick)
    circlePosition cstick;
    hidCstickRead(&cstick);
    float ax = (std::abs(cstick.dx) < kStickDeadzone) ? 0.0f : (static_cast<float>(cstick.dx) / kStickMax);
    float ay = (std::abs(cstick.dy) < kStickDeadzone) ? 0.0f : (-static_cast<float>(cstick.dy) / kStickMax);
    float aLen = std::sqrt(ax * ax + ay * ay);
    in.aimActive = (aLen > 0.12f);
    if (in.aimActive) {
        in.aimX = ax / aLen;
        in.aimY = ay / aLen;
    } else {
        in.aimX = 0.0f;
        in.aimY = 0.0f;
    }

    in.pressedA      = (kDown & KEY_A) != 0;
    in.pressedB      = (kDown & KEY_B) != 0;
    in.pressedX      = (kDown & KEY_X) != 0;
    in.pressedY      = (kDown & KEY_Y) != 0;
    in.pressedL      = (kDown & KEY_L) != 0;
    in.pressedR      = (kDown & KEY_R) != 0;
    in.pressedZL     = (kDown & KEY_ZL) != 0;
    in.pressedZR     = (kDown & KEY_ZR) != 0;
    in.pressedStart  = (kDown & KEY_START) != 0;
    in.pressedSelect = (kDown & KEY_SELECT) != 0;
    in.pressedUp     = (kDown & KEY_DUP) != 0;
    in.pressedDown   = (kDown & KEY_DDOWN) != 0;
    in.pressedLeft   = (kDown & KEY_DLEFT) != 0;
    in.pressedRight  = (kDown & KEY_DRIGHT) != 0;

    touchPosition touch;
    hidTouchRead(&touch);
    in.touchDown = (kHeld & KEY_TOUCH) != 0;
    in.touchJustDown = in.touchDown && !prevTouchDown;
    in.touchX = touch.px;
    in.touchY = touch.py;
}

int main() {
    // Enable New 3DS 804MHz CPU & L2 cache for rock-solid 60 FPS
    osSetSpeedupEnable(true);

    gfxInitDefault();
    romfsInit();
    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    C2D_Init(C2D_DEFAULT_MAX_OBJECTS);
    C2D_Prepare();

    ns::Audio3DS audio;
    audio.init(); // Gracefully no-ops if DSP firmware dump absent

    ns::Renderer3DS renderer;
    renderer.init();

    ns::SaveData save;
    ns::loadFromFile(save, kSavePath);

    static ns::GameSim sim;
    sim.init(save);

    bool prevTouch = false;
    int saveCooldown = 0;

    while (aptMainLoop()) {
        ns::InputState in;
        readInput(in, prevTouch);
        prevTouch = in.touchDown;

        sim.update(in);
        audio.playEvents(sim.sfxEvents);
        renderer.render(sim);

        // Throttled SD card save (never stalls frame loop every tick)
        if (saveCooldown > 0) saveCooldown--;
        if (sim.saveDirty && (saveCooldown == 0 || sim.state == ns::STATE_GAMEOVER || sim.state == ns::STATE_TITLE)) {
            ns::saveToFile(sim.save, kSavePath);
            sim.saveDirty = false;
            saveCooldown = 180;
        }
    }

    if (sim.saveDirty) {
        ns::saveToFile(sim.save, kSavePath);
    }

    renderer.shutdown();
    audio.shutdown();
    C2D_Fini();
    C3D_Fini();
    romfsExit();
    gfxExit();
    return 0;
}
