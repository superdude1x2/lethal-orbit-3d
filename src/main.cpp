#include <3ds.h>
#include <citro2d.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <sys/stat.h>

#include "audio_3ds.h"
#include "game_data.h"
#include "game_sim.h"
#include "render_3ds.h"

static constexpr const char* kSaveDir = "sdmc:/3ds/neon_survivor";
static constexpr const char* const kSlotPaths[3] = {
    "sdmc:/3ds/neon_survivor/save.dat",   // Slot 1 (preserves existing save automatically)
    "sdmc:/3ds/neon_survivor/save2.dat",  // Slot 2
    "sdmc:/3ds/neon_survivor/save3.dat"   // Slot 3
};
static constexpr const char* kLogPath = "sdmc:/3ds/neon_survivor/boot.log";
static constexpr int kStickDeadzone = 28; // ~18% radial deadzone to eliminate New 3DS stick drift
static constexpr float kStickMax = 154.0f;

// Keep GameSim (~41 KB) in .bss instead of on main()'s 32 KB 3DS stack!
static ns::GameSim g_sim;
static ns::SaveData g_save;
static ns::SaveData g_bootSlots[3];

static void bootLog(const char* msg) {
    FILE* f = std::fopen(kLogPath, "a");
    if (!f) return;
    std::fprintf(f, "%s\n", msg);
    std::fflush(f);
    std::fclose(f);
}

static void readInput(ns::InputState& in, bool prevTouchDown) {
    hidScanInput();
    u32 kDown = hidKeysDown();
    u32 kHeld = hidKeysHeld();

    circlePosition cpad{};
    hidCircleRead(&cpad);
    float rx = static_cast<float>(cpad.dx);
    float ry = -static_cast<float>(cpad.dy);
    float rLen = std::sqrt(rx * rx + ry * ry);
    float mx = 0.0f, my = 0.0f;
    if (rLen > static_cast<float>(kStickDeadzone)) {
        float norm = (rLen - static_cast<float>(kStickDeadzone)) / (kStickMax - static_cast<float>(kStickDeadzone));
        if (norm > 1.0f) norm = 1.0f;
        mx = (rx / rLen) * norm;
        my = (ry / rLen) * norm;
    }

    if (kHeld & KEY_DLEFT)  mx -= 1.0f;
    if (kHeld & KEY_DRIGHT) mx += 1.0f;
    if (kHeld & KEY_DUP)    my -= 1.0f;
    if (kHeld & KEY_DDOWN)  my += 1.0f;

    float mLen = std::sqrt(mx * mx + my * my);
    if (mLen > 1.0f) { mx /= mLen; my /= mLen; }
    in.moveX = mx;
    in.moveY = my;

    // Right Stick (New Nintendo 3DS C-Stick)
    circlePosition cstick{};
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

    touchPosition touch{};
    hidTouchRead(&touch);
    in.touchDown = (kHeld & KEY_TOUCH) != 0;
    in.touchJustDown = in.touchDown && !prevTouchDown;
    in.touchX = touch.px;
    in.touchY = touch.py;
}

int main() {
    mkdir("sdmc:/3ds", 0777);
    mkdir(kSaveDir, 0777);
    // Start fresh boot log every launch
    FILE* lf = std::fopen(kLogPath, "w");
    if (lf) { std::fprintf(lf, "=== Neon Survivor Boot ===\n"); std::fflush(lf); std::fclose(lf); }

    bootLog("1_gfxInitDefault");
    gfxInitDefault();

    bootLog("2_osSetSpeedupEnable");
    osSetSpeedupEnable(true);

    bootLog("3_C3D_Init");
    if (!C3D_Init(C3D_DEFAULT_CMDBUF_SIZE)) {
        bootLog("FAIL: C3D_Init");
        gfxExit();
        return 1;
    }

    bootLog("4_C2D_Init");
    if (!C2D_Init(C2D_DEFAULT_MAX_OBJECTS)) {
        bootLog("FAIL: C2D_Init");
        C3D_Fini();
        gfxExit();
        return 1;
    }
    C2D_Prepare();

    bootLog("5_audio_init");
    ns::Audio3DS audio;
    bool audioOk = audio.init(); // Gracefully no-ops if dspfirm.cdc absent
    bootLog(audioOk ? "5_audio_ok" : "5_audio_skipped");

    bootLog("6_renderer_init");
    ns::Renderer3DS renderer;
    if (!renderer.init()) {
        bootLog("FAIL: renderer.init");
        audio.shutdown();
        C2D_Fini();
        C3D_Fini();
        gfxExit();
        return 1;
    }

    bootLog("7_load_saves");
    for (int i = 0; i < 3; ++i) {
        ns::loadFromFile(g_bootSlots[i], kSlotPaths[i]);
    }
    g_save = g_bootSlots[0];

    bootLog("8_sim_init");
    g_sim.activeSlot = 0;
    g_sim.init(g_save);
    for (int i = 0; i < 3; ++i) {
        g_sim.slotPreviews[i] = g_bootSlots[i];
    }

    bootLog("9_entering_loop");
    bool prevTouch = false;
    int saveCooldown = 0;
    bool loggedFirstFrame = false;

    while (aptMainLoop()) {
        ns::InputState in;
        readInput(in, prevTouch);
        prevTouch = in.touchDown;

        g_sim.update(in);

        // Handle Save Slot switch request from bottom-screen SAVES menu
        if (g_sim.pendingSlotSwitch >= 0 && g_sim.pendingSlotSwitch < 3) {
            int nextSlot = g_sim.pendingSlotSwitch;
            g_sim.pendingSlotSwitch = -1;
            int curSlot = (g_sim.activeSlot >= 0 && g_sim.activeSlot < 3) ? g_sim.activeSlot : 0;
            if (g_sim.saveDirty) {
                ns::saveToFile(g_sim.save, kSlotPaths[curSlot]);
                g_sim.saveDirty = false;
            }
            g_sim.slotPreviews[curSlot] = g_sim.save;
            g_sim.activeSlot = nextSlot;
            g_sim.save = g_sim.slotPreviews[nextSlot];
            g_sim.mode = (g_sim.save.preferredMode < ns::NUM_MODES)
                       ? static_cast<ns::ArenaMode>(g_sim.save.preferredMode)
                       : ns::MODE_CLASSIC;
            g_sim.buildArena();
            saveCooldown = 60;
        }

        // Handle Save Slot delete/reset request from bottom-screen SAVES menu
        if (g_sim.pendingSlotDelete >= 0 && g_sim.pendingSlotDelete < 3) {
            int delSlot = g_sim.pendingSlotDelete;
            g_sim.pendingSlotDelete = -1;
            ns::initDefaultSave(g_sim.slotPreviews[delSlot]);
            ns::saveToFile(g_sim.slotPreviews[delSlot], kSlotPaths[delSlot]);
            if (delSlot == g_sim.activeSlot) {
                g_sim.save = g_sim.slotPreviews[delSlot];
                g_sim.mode = ns::MODE_CLASSIC;
                g_sim.buildArena();
                g_sim.saveDirty = false;
            }
            saveCooldown = 60;
        }

        audio.playEvents(g_sim.sfxEvents);
        {
            ns::MusicTrack track = (g_sim.state == ns::STATE_PLAYING || g_sim.state == ns::STATE_LEVELUP || g_sim.state == ns::STATE_PAUSED)
                                 ? ns::MusicTrack::LEVEL : ns::MusicTrack::MENU;
            bool muted = (g_sim.state == ns::STATE_PAUSED);
            bool slowed = (g_sim.slowActive > 0) || (g_sim.state == ns::STATE_LEVELUP);
            audio.updateMusic(track, muted, slowed, g_sim.fastForward);
        }
        renderer.render(g_sim);

        if (!loggedFirstFrame) {
            bootLog("10_first_frame_ok");
            loggedFirstFrame = true;
        }

        // Throttled SD card save (never stalls frame loop every tick)
        if (saveCooldown > 0) saveCooldown--;
        int activeIdx = (g_sim.activeSlot >= 0 && g_sim.activeSlot < 3) ? g_sim.activeSlot : 0;
        if (g_sim.saveDirty && (saveCooldown == 0 || g_sim.state == ns::STATE_GAMEOVER || g_sim.state == ns::STATE_TITLE)) {
            ns::saveToFile(g_sim.save, kSlotPaths[activeIdx]);
            g_sim.slotPreviews[activeIdx] = g_sim.save;
            g_sim.saveDirty = false;
            saveCooldown = 180;
        }
    }

    if (g_sim.saveDirty) {
        int activeIdx = (g_sim.activeSlot >= 0 && g_sim.activeSlot < 3) ? g_sim.activeSlot : 0;
        ns::saveToFile(g_sim.save, kSlotPaths[activeIdx]);
        g_sim.slotPreviews[activeIdx] = g_sim.save;
    }

    renderer.shutdown();
    audio.shutdown();
    C2D_Fini();
    C3D_Fini();
    gfxExit();
    return 0;
}
