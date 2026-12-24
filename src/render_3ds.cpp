#include "render_3ds.h"
#include <algorithm>
#include <cinttypes>
#include <cmath>
#include <cstdio>

namespace ns {

static constexpr float kTwoPi = 6.283185307f;

static inline uint32_t rgba(uint8_t r, uint8_t g, uint8_t b, uint8_t a = 255) {
    return C2D_Color32(r, g, b, a);
}

static inline uint32_t rgb(ColorRGB c, uint8_t a = 255) {
    return C2D_Color32(c.r, c.g, c.b, a);
}

bool Renderer3DS::init() {
    topTarget = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    botTarget = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
    textBuf = C2D_TextBufNew(4096);
    return topTarget && botTarget && textBuf;
}

void Renderer3DS::shutdown() {
    if (textBuf) {
        C2D_TextBufDelete(textBuf);
        textBuf = nullptr;
    }
}

void Renderer3DS::drawText(float x, float y, float scale, uint32_t color, const char* str, bool centered) {
    if (!textBuf || !str) return;
    C2D_Text txt;
    C2D_TextParse(&txt, textBuf, str);
    C2D_TextOptimize(&txt);
    u32 flags = C2D_WithColor | (centered ? C2D_AlignCenter : C2D_AlignLeft);
    C2D_DrawText(&txt, flags, x, y, 0.5f, scale, scale, color);
}

void Renderer3DS::drawRectBorder(float x, float y, float w, float h, float t, uint32_t fill, uint32_t border) {
    C2D_DrawRectSolid(x, y, 0.0f, w, h, fill);
    C2D_DrawRectSolid(x, y, 0.1f, w, t, border);
    C2D_DrawRectSolid(x, y + h - t, 0.1f, w, t, border);
    C2D_DrawRectSolid(x, y, 0.1f, t, h, border);
    C2D_DrawRectSolid(x + w - t, y, 0.1f, t, h, border);
}

void Renderer3DS::drawFocusBox(float x, float y, float w, float h, uint32_t fill,
                               uint32_t normalBorder, bool selected, int frameCounter) {
    if (selected) {
        bool pulse = ((frameCounter >> 4) & 1) == 0;
        uint32_t hi = pulse ? rgba(0, 245, 255) : rgba(255, 210, 60);
        // Subtle outer glow frame + crisp inner highlight border
        drawRectBorder(x - 2.0f, y - 2.0f, w + 4.0f, h + 4.0f, 1.5f, rgba(0, 0, 0, 0), hi);
        drawRectBorder(x, y, w, h, 2.0f, fill, hi);
    } else {
        drawRectBorder(x, y, w, h, 1.2f, fill, normalBorder);
    }
}

void Renderer3DS::drawEnemyVisual(float ex, float ey, int type, float size, float angle,
                                  float animAngle, bool hitFlash, bool shielded,
                                  int bossOrbitals, int bossSubShields) {
    if (type < 0 || type >= NUM_BESTIARY) type = 0;
    ColorRGB baseCol = kBestiary[type].color;
    uint32_t mainCol = hitFlash ? rgba(255, 255, 255) : rgb(baseCol);

    if (shielded) {
        // Segmented blue kinetic shield aura from Aegis Support
        C2D_DrawCircleSolid(ex, ey, 0.17f, size + 5.0f, rgba(0, 210, 255, 55));
        for (int k = 0; k < 6; ++k) {
            float sa = animAngle * 1.4f + (kTwoPi / 6.0f) * k;
            C2D_DrawCircleSolid(ex + std::cos(sa) * (size + 4.5f),
                                ey + std::sin(sa) * (size + 4.5f),
                                0.18f, 1.3f, rgba(120, 240, 255, 210));
        }
    }

    if (type == ENEMY_VOID_CALLER) {
        // Sleek dark chevron/triangle sniper pointing toward player
        float ca = std::cos(angle), sa = std::sin(angle);
        auto rx = [&](float lx, float ly) { return ex + lx * ca - ly * sa; };
        auto ry = [&](float lx, float ly) { return ey + lx * sa + ly * ca; };
        C2D_DrawCircleSolid(ex, ey, 0.18f, size + 3.0f, rgba(255, 34, 85, 45));
        C2D_DrawTriangle(rx( size + 4.0f, 0.0f), ry( size + 4.0f, 0.0f), rgba(255, 34, 85),
                         rx(-size, -size * 0.85f), ry(-size, -size * 0.85f), mainCol,
                         rx(-size,  size * 0.85f), ry(-size,  size * 0.85f), mainCol, 0.21f);
        C2D_DrawTriangle(rx( size, 0.0f), ry( size, 0.0f), rgba(30, 8, 22),
                         rx(-size * 0.65f, -size * 0.55f), ry(-size * 0.65f, -size * 0.55f), rgba(30, 8, 22),
                         rx(-size * 0.65f,  size * 0.55f), ry(-size * 0.65f,  size * 0.55f), rgba(30, 8, 22), 0.22f);
        C2D_DrawCircleSolid(ex, ey, 0.23f, 2.0f, rgba(255, 190, 220));
        return;
    }

    if (type == ENEMY_AEGIS) {
        // Segmented blue shield ring + glowing yellow/amber support core
        C2D_DrawCircleSolid(ex, ey, 0.18f, size + 5.0f, rgba(0, 180, 255, 50));
        for (int k = 0; k < 8; ++k) {
            float sa = animAngle + (kTwoPi / 8.0f) * k;
            C2D_DrawCircleSolid(ex + std::cos(sa) * (size + 3.0f),
                                ey + std::sin(sa) * (size + 3.0f),
                                0.19f, 2.0f, rgba(0, 220, 255, 220));
        }
        C2D_DrawCircleSolid(ex, ey, 0.21f, size * 0.72f, hitFlash ? rgba(255,255,255) : rgba(255, 200, 40));
        C2D_DrawCircleSolid(ex - 1.5f, ey - 1.5f, 0.22f, size * 0.34f, rgba(255, 250, 200));
        return;
    }

    if (type == ENEMY_DREADNOUGHT) {
        // Layered rotating Dreadnought boss: outer glow, spiked ring, dark crimson hull, tracking eye!
        C2D_DrawCircleSolid(ex, ey, 0.18f, size + 9.0f, rgba(255, 20, 60, 55));
        for (int sp = 0; sp < 8; ++sp) {
            float sa = animAngle + (kTwoPi / 8.0f) * sp;
            float ox = ex + std::cos(sa) * (size + 5.0f);
            float oy = ey + std::sin(sa) * (size + 5.0f);
            C2D_DrawCircleSolid(ox, oy, 0.19f, 3.2f, mainCol);
        }
        // Outer crimson hexagon hull with bright glowing rim
        float bhx[6], bhy[6];
        for (int h = 0; h < 6; ++h) {
            float ha = animAngle * 0.4f + (kTwoPi / 6.0f) * h;
            bhx[h] = ex + std::cos(ha) * size;
            bhy[h] = ey + std::sin(ha) * size;
        }
        for (int h = 0; h < 6; ++h) {
            int hn = (h + 1) % 6;
            C2D_DrawTriangle(ex, ey, rgba(42, 6, 16), bhx[h], bhy[h], rgba(110, 10, 28), bhx[hn], bhy[hn], rgba(110, 10, 28), 0.20f);
            C2D_DrawLine(bhx[h], bhy[h], mainCol, bhx[hn], bhy[hn], mainCol, 2.2f, 0.21f);
        }
        // Inner counter-rotating core diamond
        float c2 = std::cos(-animAngle * 1.5f), s2 = std::sin(-animAngle * 1.5f);
        float d = size * 0.68f;
        C2D_DrawTriangle(ex + c2*d, ey + s2*d, rgba(255, 80, 110),
                         ex - s2*d, ey + c2*d, rgba(160, 12, 36),
                         ex - c2*d, ey - s2*d, rgba(255, 80, 110), 0.21f);
        C2D_DrawTriangle(ex + c2*d, ey + s2*d, rgba(255, 80, 110),
                         ex - c2*d, ey - s2*d, rgba(255, 80, 110),
                         ex + s2*d, ey - c2*d, rgba(160, 12, 36), 0.21f);
        // Glowing tracking eye facing player
        float eyeX = ex + std::cos(angle) * (size * 0.28f);
        float eyeY = ey + std::sin(angle) * (size * 0.28f);
        C2D_DrawCircleSolid(eyeX, eyeY, 0.23f, 4.5f, rgba(255, 220, 80));
        C2D_DrawCircleSolid(eyeX + std::cos(angle) * 1.5f, eyeY + std::sin(angle) * 1.5f, 0.24f, 2.0f, rgba(255, 255, 255));
        // Boss orbitals & sub-shields
        for (int bo = 0; bo < bossOrbitals; ++bo) {
            float a = animAngle + (kTwoPi / bossOrbitals) * bo;
            C2D_DrawCircleSolid(ex + std::cos(a) * 32.0f, ey + std::sin(a) * 32.0f, 0.24f, 4.0f, rgba(255, 80, 120));
        }
        for (int bs = 0; bs < bossSubShields; ++bs) {
            float a = -animAngle * 1.7f + (kTwoPi / bossSubShields) * bs;
            C2D_DrawCircleSolid(ex + std::cos(a) * 24.0f, ey + std::sin(a) * 24.0f, 0.24f, 2.8f, rgba(255, 190, 80));
        }
        return;
    }

    // Standard layered glowing neon sphere (outer halo + crisp rim + dark inner body + specular highlight)
    C2D_DrawCircleSolid(ex, ey, 0.18f, size + 3.2f, hitFlash ? rgba(255,255,255,100) : rgb(baseCol, 65));
    C2D_DrawCircleSolid(ex, ey, 0.20f, size, mainCol);
    C2D_DrawCircleSolid(ex, ey, 0.21f, size * 0.72f, hitFlash ? rgba(255,255,255) : rgba(baseCol.r / 4, baseCol.g / 4, baseCol.b / 4, 240));
    C2D_DrawCircleSolid(ex - size * 0.24f, ey - size * 0.24f, 0.22f, size * 0.34f, rgba(255, 255, 255, 210));
}

void Renderer3DS::drawShip(float sx, float sy, float angle, int skinIdx, int hatIdx, float scale) {
    if (skinIdx < 0 || skinIdx >= NUM_SKINS) skinIdx = 0;
    const SkinDef& sk = kSkins[skinIdx];

    float ca = std::cos(angle);
    float sa = std::sin(angle);
    auto rotX = [&](float lx, float ly) { return sx + (lx * ca - ly * sa) * scale; };
    auto rotY = [&](float lx, float ly) { return sy + (lx * sa + ly * ca) * scale; };

    // Glow backing
    C2D_DrawCircleSolid(sx, sy, 0.2f, 11.0f * scale, rgb(sk.glow, 70));

    // Thruster flame
    C2D_DrawTriangle(
        rotX(-6.0f, -3.5f), rotY(-6.0f, -3.5f), rgb(sk.thrust, 230),
        rotX(-6.0f,  3.5f), rotY(-6.0f,  3.5f), rgb(sk.thrust, 230),
        rotX(-13.0f, 0.0f), rotY(-13.0f, 0.0f), rgb(sk.thrust, 80),
        0.25f
    );

    // Main hexagonal neon hull (matching Windows version)
    float hexR = 8.5f * scale;
    float hxV[6], hyV[6];
    for (int i = 0; i < 6; ++i) {
        float a = angle + (kTwoPi / 6.0f) * i;
        hxV[i] = sx + std::cos(a) * hexR;
        hyV[i] = sy + std::sin(a) * hexR;
    }
    for (int i = 0; i < 6; ++i) {
        int j = (i + 1) % 6;
        C2D_DrawTriangle(sx, sy, rgb(sk.core),
                         hxV[i], hyV[i], rgb(sk.rim),
                         hxV[j], hyV[j], rgb(sk.rim), 0.30f);
    }
    // Crisp glowing hex outline
    for (int i = 0; i < 6; ++i) {
        int j = (i + 1) % 6;
        C2D_DrawLine(hxV[i], hyV[i], rgb(sk.rim), hxV[j], hyV[j], rgb(sk.rim), 1.4f * scale, 0.31f);
    }
    // Forward direction nose dot
    C2D_DrawCircleSolid(sx + std::cos(angle) * (hexR * 0.55f),
                        sy + std::sin(angle) * (hexR * 0.55f),
                        0.32f, 2.0f * scale, rgb(sk.thrust));

    // Cosmetic Hats (all 15 supported visually!)
    float hx = sx;
    float hy = sy - 8.5f * scale;
    switch (hatIdx) {
        case 1: // TOP_HAT
            C2D_DrawRectSolid(hx - 6 * scale, hy + 2 * scale, 0.35f, 12 * scale, 2 * scale, rgba(20,20,26));
            C2D_DrawRectSolid(hx - 4 * scale, hy - 5 * scale, 0.35f, 8 * scale, 7 * scale, rgba(20,20,26));
            C2D_DrawRectSolid(hx - 4 * scale, hy, 0.36f, 8 * scale, 1.5f * scale, rgba(0,245,255));
            break;
        case 2: // PIRATE
            C2D_DrawTriangle(hx - 8 * scale, hy + 2 * scale, rgba(25,20,25),
                             hx + 8 * scale, hy + 2 * scale, rgba(25,20,25),
                             hx, hy - 5 * scale, rgba(255,215,0), 0.35f);
            break;
        case 3: // VIKING
            C2D_DrawCircleSolid(hx, hy + 1 * scale, 0.35f, 4.5f * scale, rgba(160,170,185));
            C2D_DrawTriangle(hx - 4 * scale, hy, rgba(245,245,220), hx - 8 * scale, hy - 5 * scale, rgba(255,255,255), hx - 2 * scale, hy - 2 * scale, rgba(245,245,220), 0.36f);
            C2D_DrawTriangle(hx + 4 * scale, hy, rgba(245,245,220), hx + 8 * scale, hy - 5 * scale, rgba(255,255,255), hx + 2 * scale, hy - 2 * scale, rgba(245,245,220), 0.36f);
            break;
        case 4: // CAT_EARS
            C2D_DrawTriangle(hx - 6 * scale, hy + 2 * scale, rgba(255,80,200), hx - 3 * scale, hy - 5 * scale, rgba(255,200,240), hx - 1 * scale, hy + 2 * scale, rgba(255,80,200), 0.35f);
            C2D_DrawTriangle(hx + 1 * scale, hy + 2 * scale, rgba(255,80,200), hx + 3 * scale, hy - 5 * scale, rgba(255,200,240), hx + 6 * scale, hy + 2 * scale, rgba(255,80,200), 0.35f);
            break;
        case 5: // WIZARD
            C2D_DrawTriangle(hx - 6 * scale, hy + 2 * scale, rgba(60,40,180), hx + 6 * scale, hy + 2 * scale, rgba(60,40,180), hx, hy - 9 * scale, rgba(255,230,80), 0.35f);
            break;
        case 6: // CHEF
            C2D_DrawCircleSolid(hx - 3 * scale, hy - 2 * scale, 0.35f, 3.5f * scale, rgba(250,250,255));
            C2D_DrawCircleSolid(hx + 3 * scale, hy - 2 * scale, 0.35f, 3.5f * scale, rgba(250,250,255));
            C2D_DrawCircleSolid(hx, hy - 4 * scale, 0.35f, 4.0f * scale, rgba(255,255,255));
            break;
        case 7: // SOMBRERO
            C2D_DrawRectSolid(hx - 9 * scale, hy + 1 * scale, 0.35f, 18 * scale, 2.5f * scale, rgba(255,180,40));
            C2D_DrawRectSolid(hx - 3.5f * scale, hy - 4 * scale, 0.35f, 7 * scale, 5 * scale, rgba(255,60,80));
            break;
        case 8: // BEANIE
            C2D_DrawCircleSolid(hx, hy + 1 * scale, 0.35f, 4.5f * scale, rgba(0,220,255));
            C2D_DrawRectSolid(hx - 6 * scale, hy - 4.5f * scale, 0.36f, 12 * scale, 1.5f * scale, rgba(255,220,0));
            break;
        case 9: // HALO
            C2D_DrawCircleSolid(hx, hy - 3 * scale, 0.34f, 6.5f * scale, rgba(255,240,120,120));
            C2D_DrawCircleSolid(hx, hy - 3 * scale, 0.35f, 4.0f * scale, rgba(4,6,16,255));
            break;
        case 10: // SAMURAI
            C2D_DrawRectSolid(hx - 6 * scale, hy, 0.35f, 12 * scale, 3 * scale, rgba(190,25,40));
            C2D_DrawTriangle(hx - 6 * scale, hy, rgba(255,215,0), hx, hy - 6 * scale, rgba(255,235,120), hx + 6 * scale, hy, rgba(255,215,0), 0.36f);
            break;
        case 11: // ASTRONAUT
            C2D_DrawCircleSolid(sx, sy, 0.35f, 10.0f * scale, rgba(160,240,255,80));
            break;
        case 12: // DEMON
            C2D_DrawTriangle(hx - 5 * scale, hy + 2 * scale, rgba(255,20,50), hx - 8 * scale, hy - 6 * scale, rgba(255,100,100), hx - 1 * scale, hy + 1 * scale, rgba(180,0,30), 0.35f);
            C2D_DrawTriangle(hx + 5 * scale, hy + 2 * scale, rgba(255,20,50), hx + 8 * scale, hy - 6 * scale, rgba(255,100,100), hx + 1 * scale, hy + 1 * scale, rgba(180,0,30), 0.35f);
            break;
        case 13: // CROWN
            C2D_DrawRectSolid(hx - 6 * scale, hy, 0.35f, 12 * scale, 3 * scale, rgba(255,215,0));
            C2D_DrawTriangle(hx - 6 * scale, hy, rgba(255,215,0), hx - 5 * scale, hy - 5 * scale, rgba(0,245,255), hx - 2 * scale, hy, rgba(255,215,0), 0.36f);
            C2D_DrawTriangle(hx - 2 * scale, hy, rgba(255,215,0), hx, hy - 6 * scale, rgba(255,34,85), hx + 2 * scale, hy, rgba(255,215,0), 0.36f);
            C2D_DrawTriangle(hx + 2 * scale, hy, rgba(255,215,0), hx + 5 * scale, hy - 5 * scale, rgba(0,245,255), hx + 6 * scale, hy, rgba(255,215,0), 0.36f);
            break;
        case 14: // MILLIONAIRE
            C2D_DrawRectSolid(hx - 6 * scale, hy + 2 * scale, 0.35f, 12 * scale, 2 * scale, rgba(255,215,0));
            C2D_DrawRectSolid(hx - 4 * scale, hy - 6 * scale, 0.35f, 8 * scale, 8 * scale, rgba(255,235,90));
            C2D_DrawRectSolid(hx - 4 * scale, hy - 1 * scale, 0.36f, 8 * scale, 2 * scale, rgba(0,255,140));
            break;
        default: break;
    }
}

void Renderer3DS::renderTop(const GameSim& sim) {
    C2D_TargetClear(topTarget, rgba(4, 6, 16));
    C2D_SceneBegin(topTarget);

    // Parallax starfield
    for (int i = 0; i < MAX_STARS; ++i) {
        const Star& st = sim.stars[i];
        C2D_DrawRectSolid(st.x, st.y, 0.0f, st.size, st.size, rgba(st.bright, st.bright, 255, 190));
    }

    // Screen shake offset
    float shX = 0.0f, shY = 0.0f;
    if (sim.shake > 0.2f) {
        shX = std::sin(static_cast<float>(sim.frames) * 2.1f) * sim.shake * 0.6f;
        shY = std::cos(static_cast<float>(sim.frames) * 2.7f) * sim.shake * 0.6f;
    }
    float ox = -sim.camX + shX;
    float oy = -sim.camY + shY;

    // Subtle neon grid
    uint32_t gridCol = sim.slowActive > 0 ? rgba(130, 0, 220, 45) : rgba(0, 120, 160, 35);
    int gxStart = static_cast<int>(sim.camX / 40.0f) * 40;
    for (int gx = gxStart; gx < sim.camX + TOP_W + 40; gx += 40) {
        if (gx >= 0 && gx <= sim.arenaW)
            C2D_DrawRectSolid(gx + ox, std::max(0.0f, oy), 0.01f, 1.0f, TOP_H, gridCol);
    }
    int gyStart = static_cast<int>(sim.camY / 40.0f) * 40;
    for (int gy = gyStart; gy < sim.camY + TOP_H + 40; gy += 40) {
        if (gy >= 0 && gy <= sim.arenaH)
            C2D_DrawRectSolid(std::max(0.0f, ox), gy + oy, 0.01f, TOP_W, 1.0f, gridCol);
    }

    // Arena border
    drawRectBorder(ox, oy, sim.arenaW, sim.arenaH, 2.0f, rgba(0,0,0,0), rgba(0, 245, 255, 130));

    // Wardrobe live character preview (clean dark neon grid, no frozen last run!)
    if (sim.state == STATE_WARDROBE) {
        float cx = TOP_W * 0.5f;
        float cy = TOP_H * 0.54f;
        int previewSkin = (sim.wardrobeTab == 0) ? sim.wardrobeCursor : sim.save.equippedSkin;
        int previewHat  = (sim.wardrobeTab == 1) ? sim.wardrobeCursor : sim.save.equippedHat;
        float rot = static_cast<float>(sim.frames) * 0.015f - 1.57f;
        C2D_DrawCircleSolid(cx, cy, 0.15f, 52.0f, rgb(kSkins[previewSkin].glow, 45));
        drawShip(cx, cy, rot, previewSkin, previewHat, 2.6f);
        drawText(cx, 18.0f, 0.60f, rgba(0, 245, 255), "WARDROBE PREVIEW", true);
        char wb[96];
        std::snprintf(wb, sizeof(wb), "%s   //   %s", kSkins[previewSkin].name, kHats[previewHat].name);
        drawText(cx, 206.0f, 0.40f, rgba(235, 245, 255), wb, true);
        return;
    }


    // Ability Archive live animated preview (clean dark neon grid, no frozen last run!)
    if (sim.state == STATE_ARCHIVE) {
        float cx = TOP_W * 0.5f;
        float cy = TOP_H * 0.54f;
        float t = static_cast<float>(sim.frames) * 0.05f;
        int id = sim.archiveCursor;
        if (id < 0 || id >= NUM_UPGRADES) id = 0;
        const UpgradeDef& u = kUpgrades[id];
        int sk = sim.save.equippedSkin;
        int ht = sim.save.equippedHat;

        drawText(cx, 16.0f, 0.56f, rgba(0, 245, 255), "ABILITY ARCHIVE", true);
        C2D_DrawCircleSolid(cx, cy, 0.12f, 56.0f, rgba(0, 180, 255, 22));

        // Position ship on left for directional weapons, centered for radial/utility upgrades
        float sx = cx, sy = cy;
        float shipRot = 0.0f;
        bool drawShipNow = true;

        switch (id) {
            case UPG_REPAIR: {
                float pulse = 18.0f + std::fmod(t * 14.0f, 28.0f);
                uint8_t a = static_cast<uint8_t>(std::max(0.0f, 200.0f - (pulse - 18.0f) * 6.5f));
                drawRectBorder(cx - pulse, cy - pulse, pulse * 2.0f, pulse * 2.0f, 1.2f, rgba(0,0,0,0), rgba(0, 255, 160, a));
                for (int i = 0; i < 4; ++i) {
                    float px = cx + std::cos(t + i * 1.57f) * 26.0f;
                    float py = cy + std::sin(t * 0.8f + i * 1.57f) * 18.0f - std::fmod(t * 8.0f + i * 6.0f, 16.0f);
                    C2D_DrawRectSolid(px - 1.5f, py - 5.0f, 0.28f, 3.0f, 10.0f, rgba(0, 255, 160, 210));
                    C2D_DrawRectSolid(px - 5.0f, py - 1.5f, 0.28f, 10.0f, 3.0f, rgba(0, 255, 160, 210));
                }
                shipRot = -1.57f;
                break;
            }
            case UPG_PLATING: {
                float sr = 30.0f + std::sin(t * 1.6f) * 2.0f;
                float srot = t * 0.35f;
                for (int i = 0; i < 6; ++i) {
                    float a0 = srot + (kTwoPi / 6.0f) * i;
                    float a1 = srot + (kTwoPi / 6.0f) * ((i + 1) % 6);
                    C2D_DrawLine(cx + std::cos(a0) * sr, cy + std::sin(a0) * sr, rgba(0, 220, 255, 220),
                                 cx + std::cos(a1) * sr, cy + std::sin(a1) * sr, rgba(0, 220, 255, 220), 1.8f, 0.29f);
                }
                shipRot = srot;
                break;
            }
            case UPG_THRUSTERS: {
                sx = cx + 18.0f + std::sin(t * 1.2f) * 12.0f;
                for (int i = 0; i < 7; ++i) {
                    float ly = cy - 36.0f + i * 12.0f;
                    float lx = cx - 90.0f + std::fmod(t * 110.0f + i * 37.0f, 130.0f);
                    C2D_DrawLine(lx, ly, rgba(0, 245, 255, 0), lx + 34.0f, ly, rgba(0, 245, 255, 180), 1.6f, 0.18f);
                }
                // Afterimages
                drawShip(sx - 20.0f, sy, 0.0f, sk, ht, 1.5f);
                C2D_DrawCircleSolid(sx - 20.0f, sy, 0.23f, 16.0f, rgba(6, 10, 20, 140));
                break;
            }
            case UPG_OVERCLOCK: {
                sx = cx - 64.0f;
                for (int i = 0; i < 5; ++i) {
                    float bx = sx + 24.0f + std::fmod(t * 145.0f + i * 32.0f, 160.0f);
                    C2D_DrawCircleSolid(bx, sy, 0.25f, 4.2f, rgba(255, 200, 60));
                    C2D_DrawLine(bx - 12.0f, sy, rgba(255, 140, 20, 40), bx, sy, rgba(255, 220, 100, 230), 2.5f, 0.24f);
                }
                C2D_DrawCircleSolid(sx + 18.0f, sy, 0.26f, 6.0f + std::sin(t * 8.0f) * 2.5f, rgba(255, 200, 60, 120));
                break;
            }
            case UPG_MULTISHOT: {
                sx = cx - 64.0f;
                for (int lane = -1; lane <= 1; ++lane) {
                    float ang = lane * 0.24f;
                    for (int i = 0; i < 3; ++i) {
                        float dist = 24.0f + std::fmod(t * 100.0f + i * 52.0f, 155.0f);
                        float bx = sx + std::cos(ang) * dist;
                        float by = sy + std::sin(ang) * dist;
                        C2D_DrawCircleSolid(bx, by, 0.25f, 3.8f, rgba(0, 245, 255));
                    }
                }
                break;
            }
            case UPG_EXPAND: {
                float r = 36.0f + std::sin(t * 1.4f) * 22.0f;
                for (int i = 0; i < 3; ++i) {
                    float a = t * 1.1f + (kTwoPi / 3.0f) * i;
                    float obx = cx + std::cos(a) * r;
                    float oby = cy + std::sin(a) * r;
                    float sa = t * 3.0f + i;
                    float c0 = std::cos(sa) * 4.6f, s0 = std::sin(sa) * 4.6f;
                    C2D_DrawTriangle(obx + c0 - s0, oby + s0 + c0, rgba(255,255,255),
                                     obx - c0 - s0, oby - s0 + c0, rgba(255,255,255),
                                     obx - c0 + s0, oby - s0 - c0, rgba(255,255,255), 0.28f);
                    C2D_DrawTriangle(obx + c0 - s0, oby + s0 + c0, rgba(255,255,255),
                                     obx - c0 + s0, oby - s0 - c0, rgba(255,255,255),
                                     obx + c0 + s0, oby + s0 - c0, rgba(255,255,255), 0.28f);
                }
                shipRot = -1.57f;
                break;
            }
            case UPG_ORBITAL: {
                for (int i = 0; i < 4; ++i) {
                    float a = t * 1.6f + (kTwoPi / 4.0f) * i;
                    float obx = cx + std::cos(a) * 38.0f;
                    float oby = cy + std::sin(a) * 38.0f;
                    float sa = t * 3.2f + i * 0.8f;
                    float c0 = std::cos(sa) * 4.5f, s0 = std::sin(sa) * 4.5f;
                    C2D_DrawCircleSolid(obx, oby, 0.26f, 6.2f, rgba(255, 255, 255, 75));
                    C2D_DrawTriangle(obx + c0 - s0, oby + s0 + c0, rgba(255,255,255),
                                     obx - c0 - s0, oby - s0 + c0, rgba(255,255,255),
                                     obx - c0 + s0, oby - s0 - c0, rgba(255,255,255), 0.28f);
                    C2D_DrawTriangle(obx + c0 - s0, oby + s0 + c0, rgba(255,255,255),
                                     obx - c0 + s0, oby - s0 - c0, rgba(255,255,255),
                                     obx + c0 + s0, oby + s0 - c0, rgba(255,255,255), 0.28f);
                }
                shipRot = -1.57f;
                break;
            }
            case UPG_MAGNET: {
                float mr = 58.0f + std::sin(t * 2.0f) * 5.0f;
                int segs = 24;
                for (int k = 0; k < segs; k += 2) {
                    float a0 = t * 0.25f + (kTwoPi / segs) * k;
                    float a1 = t * 0.25f + (kTwoPi / segs) * (k + 1);
                    C2D_DrawLine(cx + std::cos(a0) * mr, cy + std::sin(a0) * mr, rgba(60, 255, 130, 140),
                                 cx + std::cos(a1) * mr, cy + std::sin(a1) * mr, rgba(60, 255, 130, 140), 1.4f, 0.18f);
                }
                for (int i = 0; i < 6; ++i) {
                    float p = std::fmod(t * 0.7f + i * 0.17f, 1.0f);
                    float dist = 56.0f * (1.0f - p) + 12.0f * p;
                    float a = (kTwoPi / 6.0f) * i + t * 0.2f;
                    C2D_DrawCircleSolid(cx + std::cos(a) * dist, cy + std::sin(a) * dist, 0.24f, 3.6f, rgba(0, 255, 180));
                }
                shipRot = -1.57f;
                break;
            }
            case UPG_SPIN: {
                for (int i = 0; i < 4; ++i) {
                    float a = t * 3.8f + (kTwoPi / 4.0f) * i;
                    float obx = cx + std::cos(a) * 40.0f;
                    float oby = cy + std::sin(a) * 40.0f;
                    for (int tr = 1; tr <= 3; ++tr) {
                        float ta = a - tr * 0.22f;
                        C2D_DrawCircleSolid(cx + std::cos(ta) * 40.0f, cy + std::sin(ta) * 40.0f,
                                            0.23f, 3.8f - tr * 0.6f, rgba(0, 245, 255, 140 - tr * 35));
                    }
                    float sa = t * 6.0f + i;
                    float c0 = std::cos(sa) * 4.5f, s0 = std::sin(sa) * 4.5f;
                    C2D_DrawTriangle(obx + c0 - s0, oby + s0 + c0, rgba(255,255,255),
                                     obx - c0 - s0, oby - s0 + c0, rgba(255,255,255),
                                     obx - c0 + s0, oby - s0 - c0, rgba(255,255,255), 0.28f);
                    C2D_DrawTriangle(obx + c0 - s0, oby + s0 + c0, rgba(255,255,255),
                                     obx - c0 + s0, oby - s0 - c0, rgba(255,255,255),
                                     obx + c0 + s0, oby + s0 - c0, rgba(255,255,255), 0.28f);
                }
                shipRot = -1.57f;
                break;
            }
            case UPG_PHALANX: {
                sx = cx - 24.0f;
                for (int k = -6; k <= 6; ++k) {
                    float a = (k / 6.0f) * 0.95f;
                    C2D_DrawCircleSolid(sx + std::cos(a) * 34.0f, sy + std::sin(a) * 34.0f,
                                        0.28f, 3.6f, rgba(0, 245, 255, 235));
                }
                // Incoming red shots stopping at arc
                for (int i = 0; i < 3; ++i) {
                    float p = std::fmod(t * 0.85f + i * 0.33f, 1.0f);
                    float bx = sx + 120.0f * (1.0f - p) + 36.0f * p;
                    float by = sy + (i - 1) * 16.0f;
                    C2D_DrawCircleSolid(bx, by, 0.25f, 3.5f, rgba(255, 60, 80));
                }
                break;
            }
            case UPG_SUB_SHIELD: {
                for (int i = 0; i < 4; ++i) {
                    float a = -t * 2.4f + (kTwoPi / 4.0f) * i;
                    float sx2 = cx + std::cos(a) * 32.0f;
                    float sy2 = cy + std::sin(a) * 32.0f;
                    float ta = a - 1.57f;
                    float ca = std::cos(ta), sa = std::sin(ta);
                    C2D_DrawTriangle(sx2 + ca * 6.5f, sy2 + sa * 6.5f, rgba(190, 90, 255),
                                     sx2 - ca * 4.2f - sa * 4.6f, sy2 - sa * 4.2f + ca * 4.6f, rgba(120, 30, 200),
                                     sx2 - ca * 4.2f + sa * 4.6f, sy2 - sa * 4.2f - ca * 4.6f, rgba(120, 30, 200), 0.28f);
                }
                shipRot = -1.57f;
                break;
            }
            case UPG_DRONE: {
                sx = cx - 52.0f;
                float tx = cx + 68.0f, ty = cy + std::sin(t * 0.9f) * 20.0f;
                drawEnemyVisual(tx, ty, ENEMY_SCRAPPER, 10.0f, 3.14f, t, false, false, 0, 0);
                for (int i = 0; i < 2; ++i) {
                    float a = t * 1.9f + i * 3.14f;
                    float dx = tx + std::cos(a) * 32.0f;
                    float dy = ty + std::sin(a) * 26.0f;
                    float da = std::atan2(ty - dy, tx - dx);
                    float ca = std::cos(da), sa = std::sin(da);
                    C2D_DrawTriangle(dx + ca * 6.5f, dy + sa * 6.5f, rgba(255, 255, 255),
                                     dx - ca * 4.0f - sa * 4.0f, dy - sa * 4.0f + ca * 4.0f, rgba(200, 220, 255),
                                     dx - ca * 4.0f + sa * 4.0f, dy - sa * 4.0f - ca * 4.0f, rgba(200, 220, 255), 0.28f);
                }
                break;
            }
            case UPG_NEON_BEAM: {
                sx = cx - 72.0f;
                float tx = cx + 82.0f;
                float bw = 4.5f + std::sin(t * 6.0f) * 1.2f;
                C2D_DrawLine(sx + 16.0f, sy, rgba(0, 245, 255, 235), tx, sy, rgba(0, 245, 255, 160), bw, 0.24f);
                C2D_DrawLine(sx + 16.0f, sy, rgba(255, 255, 255, 235), tx, sy, rgba(255, 255, 255, 120), bw * 0.4f, 0.25f);
                C2D_DrawCircleSolid(tx, sy, 0.27f, 9.0f + std::sin(t * 10.0f) * 2.5f, rgba(0, 245, 255, 140));
                drawEnemyVisual(tx, sy, ENEMY_BRUTE, 12.0f, 3.14f, t, (sim.frames & 4) != 0, false, 0, 0);
                break;
            }
            case UPG_NANO_REGEN: {
                float flap = std::sin(t * 2.6f) * 6.0f;
                C2D_DrawTriangle(cx - 10.0f, cy, rgba(200, 255, 230, 220),
                                 cx - 44.0f, cy - 22.0f + flap, rgba(200, 255, 230, 220),
                                 cx - 34.0f, cy + 12.0f + flap * 0.5f, rgba(255, 255, 255, 110), 0.26f);
                C2D_DrawTriangle(cx + 10.0f, cy, rgba(200, 255, 230, 220),
                                 cx + 44.0f, cy - 22.0f + flap, rgba(200, 255, 230, 220),
                                 cx + 34.0f, cy + 12.0f + flap * 0.5f, rgba(255, 255, 255, 110), 0.26f);
                shipRot = -1.57f;
                break;
            }
            case UPG_VOID_ANCHOR: {
                sx = cx - 64.0f;
                float vx = cx + 44.0f;
                float pr = 44.0f + std::sin(t * 2.2f) * 5.0f;
                C2D_DrawCircleSolid(vx, cy, 0.14f, pr, rgba(120, 0, 255, 70));
                C2D_DrawCircleSolid(vx, cy, 0.18f, 12.0f, rgba(220, 120, 255, 235));
                for (int i = 0; i < 6; ++i) {
                    float a = t * 2.2f + (kTwoPi / 6.0f) * i;
                    float dist = 16.0f + std::fmod(t * -24.0f + 200.0f + i * 7.0f, 34.0f);
                    C2D_DrawCircleSolid(vx + std::cos(a) * dist, cy + std::sin(a) * dist, 0.22f, 3.2f, rgba(255, 80, 140));
                }
                break;
            }
            case UPG_COMPACT_SHIELD: {
                float outer = 34.0f - std::fmod(t * 10.0f, 16.0f);
                for (int i = 0; i < 16; i += 2) {
                    float a0 = (kTwoPi / 16.0f) * i + t * 0.5f;
                    float a1 = (kTwoPi / 16.0f) * (i + 1) + t * 0.5f;
                    C2D_DrawLine(cx + std::cos(a0) * outer, cy + std::sin(a0) * outer, rgba(255, 200, 60, 190),
                                 cx + std::cos(a1) * outer, cy + std::sin(a1) * outer, rgba(255, 200, 60, 190), 1.4f, 0.24f);
                }
                shipRot = -1.57f;
                break;
            }
            default: break;
        }

        if (drawShipNow) {
            drawShip(sx, sy, shipRot, sk, ht, 1.75f);
        }

        char ab[80];
        int reqBoss = GameSim::getUpgradeUnlockBoss(id);
        if (reqBoss == 0) std::snprintf(ab, sizeof(ab), "%s   //   AVAILABLE FROM LVL 1", u.fullName);
        else std::snprintf(ab, sizeof(ab), "%s   //   UNLOCKS AFTER BOSS #%d", u.fullName, reqBoss);
        drawText(cx, 208.0f, 0.38f, rgba(235, 245, 255), ab, true);
        return;
    }

    // Bestiary top-screen preview (clean dark neon grid, silhouette when locked!)
    if (sim.state == STATE_BESTIARY) {
        float cx = TOP_W * 0.5f;
        float cy = TOP_H * 0.52f;
        int idx = sim.bestiaryCursor;
        if (idx < 0 || idx >= NUM_BESTIARY) idx = 0;
        bool unlocked = (sim.save.enemyKills[idx] > 0);
        drawText(cx, 18.0f, 0.56f, rgba(255, 60, 100), "THREAT DATABASE", true);
        if (!unlocked) {
            C2D_DrawCircleSolid(cx, cy, 0.18f, 38.0f, rgba(24, 16, 30, 235));
            drawRectBorder(cx - 42.0f, cy - 42.0f, 84.0f, 84.0f, 1.5f, rgba(0, 0, 0, 0), rgba(110, 60, 85, 190));
            drawText(cx, cy - 18.0f, 1.0f, rgba(160, 100, 130), "?", true);
            drawText(cx, 206.0f, 0.40f, rgba(200, 140, 160), "LOCKED  //  DEFEAT 1 TO UNLOCK", true);
        } else {
            const BestiaryDef& b = kBestiary[idx];
            C2D_DrawCircleSolid(cx, cy, 0.14f, 52.0f, rgb(b.color, 40));
            drawEnemyVisual(cx, cy, idx, idx == ENEMY_DREADNOUGHT ? 30.0f : 26.0f,
                            -1.57f, static_cast<float>(sim.frames) * 0.035f, false,
                            idx == ENEMY_AEGIS,
                            idx == ENEMY_DREADNOUGHT ? 3 : 0,
                            idx == ENEMY_DREADNOUGHT ? 2 : 0);
            char bb[80];
            std::snprintf(bb, sizeof(bb), "%s   //   KILLS: %" PRIu32, b.name, sim.save.enemyKills[idx]);
            drawText(cx, 206.0f, 0.40f, rgb(b.color), bb, true);
        }
        return;
    }

    // Title screen showcase
    if (sim.state == STATE_TITLE) {
        float cx = TOP_W * 0.5f;
        float cy = TOP_H * 0.54f;
        drawShip(cx, cy, -1.57f, sim.save.equippedSkin, sim.save.equippedHat, 2.1f);
        for (int i = 0; i < 3; ++i) {
            float a = sim.player.orbitAngle + (kTwoPi / 3.0f) * i;
            C2D_DrawCircleSolid(cx + std::cos(a) * 44.0f, cy + std::sin(a) * 44.0f, 0.25f, 4.5f, rgb(getEvoColor(sim.save.equippedSkin)));
        }
        drawText(cx, 20.0f, 0.78f, rgba(0, 245, 255), "NEON SURVIVOR", true);
        drawText(cx, 46.0f, 0.48f, rgba(255, 34, 85), "LETHAL ORBIT  //  NEW 3DS", true);
        drawText(cx, 212.0f, 0.38f, rgba(170, 220, 240), "L-STICK: MOVE   C-STICK: AIM   TAP BOTTOM TO PLAY", true);
        return;
    }

    // Obstacles
    for (int i = 0; i < sim.obstacleCount; ++i) {
        const Obstacle& o = sim.obstacles[i];
        drawRectBorder(o.x + ox, o.y + oy, o.w, o.h, 1.5f, rgba(12, 24, 42, 230), rgba(0, 245, 255, 180));
    }

    // Void Anchors
    for (int i = 0; i < sim.anchorCount; ++i) {
        const VoidAnchor& va = sim.anchors[i];
        C2D_DrawCircleSolid(va.x + ox, va.y + oy, 0.1f, va.radius * 0.5f, rgba(120, 0, 255, 65));
        C2D_DrawCircleSolid(va.x + ox, va.y + oy, 0.12f, 6.0f, rgba(220, 120, 255, 230));
    }

    // Gems
    for (int i = 0; i < sim.gemCount; ++i) {
        const Gem& g = sim.gems[i];
        C2D_DrawCircleSolid(g.x + ox, g.y + oy, 0.15f, 2.8f, rgba(0, 255, 180));
    }

    // Neon Beam (aimed via C-Stick!)
    if (sim.beamLevel > 0) {
        bool evo = (sim.uLevels[UPG_NEON_BEAM] >= 10);
        ColorRGB bc = evo ? getEvoColor(sim.save.equippedSkin) : ColorRGB{0, 245, 255};
        float len = 135.0f + sim.beamLevel * 12.0f;
        float bx2 = sim.player.x + std::cos(sim.player.beamAngle) * len;
        float by2 = sim.player.y + std::sin(sim.player.beamAngle) * len;
        C2D_DrawLine(sim.player.x + ox, sim.player.y + oy, rgb(bc, 210),
                     bx2 + ox, by2 + oy, rgb(bc, 60), evo ? 6.0f : 3.2f, 0.22f);
    }

    // Phalanx Shield indicator arc (C-Stick aimed!)
    if (sim.deflectorLevel > 0) {
        bool evo = (sim.uLevels[UPG_PHALANX] >= 10);
        ColorRGB pc = evo ? getEvoColor(sim.save.equippedSkin) : ColorRGB{0, 245, 255};
        float halfArc = 0.52f + std::min(0.65f, sim.deflectorLevel * 0.07f);
        for (int k = -4; k <= 4; ++k) {
            float a = sim.player.aimAngle + (k / 4.0f) * halfArc;
            C2D_DrawCircleSolid(sim.player.x + ox + std::cos(a) * 20.0f,
                                sim.player.y + oy + std::sin(a) * 20.0f,
                                0.26f, 2.4f, rgb(pc, 230));
        }
    }

    // Yellow orientation dot removed per user request

    // Orbitals: glowing white squares spinning around their own center while orbiting!
    bool evoOrb = (sim.uLevels[UPG_ORBITAL] >= 10);
    ColorRGB oc = evoOrb ? getEvoColor(sim.save.equippedSkin) : ColorRGB{255, 255, 255};
    for (int i = 0; i < sim.orbitalsCount; ++i) {
        float a = sim.player.orbitAngle + (kTwoPi / sim.orbitalsCount) * i;
        float obx = sim.player.x + ox + std::cos(a) * sim.player.orbitalDist;
        float oby = sim.player.y + oy + std::sin(a) * sim.player.orbitalDist;
        float selfAng = static_cast<float>(sim.frames) * 0.14f + i * 0.8f;
        float r = 2.3f; // 50% smaller glowing white spinning squares!
        float c0 = std::cos(selfAng), s0 = std::sin(selfAng);
        float px[4] = { obx + ( c0 - s0) * r, obx + (-c0 - s0) * r, obx + (-c0 + s0) * r, obx + ( c0 + s0) * r };
        float py[4] = { oby + ( s0 + c0) * r, oby + (-s0 + c0) * r, oby + (-s0 - c0) * r, oby + ( s0 - c0) * r };
        C2D_DrawCircleSolid(obx, oby, 0.26f, 3.4f, rgb(oc, 75)); // soft glow
        C2D_DrawTriangle(px[0], py[0], rgb(oc), px[1], py[1], rgb(oc), px[2], py[2], rgb(oc), 0.28f);
        C2D_DrawTriangle(px[0], py[0], rgb(oc), px[2], py[2], rgb(oc), px[3], py[3], rgb(oc), 0.28f);
    }
    for (int i = 0; i < sim.subShieldCount; ++i) {
        float a = sim.player.subOrbitAngle + (kTwoPi / sim.subShieldCount) * i;
        float sx = sim.player.x + ox + std::cos(a) * 18.0f;
        float sy = sim.player.y + oy + std::sin(a) * 18.0f;
        float ta = a + 1.57f;
        float ca = std::cos(ta), sa = std::sin(ta);
        uint32_t pCol = (sim.uLevels[UPG_SUB_SHIELD] >= 10) ? rgb(getEvoColor(sim.save.equippedSkin)) : rgba(190, 90, 255);
        C2D_DrawTriangle(sx + ca * 3.4f, sy + sa * 3.4f, pCol,
                         sx - ca * 2.2f - sa * 2.4f, sy - sa * 2.2f + ca * 2.4f, rgba(120, 30, 200),
                         sx - ca * 2.2f + sa * 2.4f, sy - sa * 2.2f - ca * 2.4f, rgba(120, 30, 200), 0.28f);
    }

    // Companion drones: mini white triangles pointing along velocity/aim
    for (int i = 0; i < sim.droneCount; ++i) {
        const Drone& dr = sim.drones[i];
        float dx = dr.x + ox, dy = dr.y + oy;
        float da = (std::fabs(dr.vx) + std::fabs(dr.vy) > 0.2f) ? std::atan2(dr.vy, dr.vx) : sim.player.aimAngle;
        float ca = std::cos(da), sa = std::sin(da);
        uint32_t dCol = (sim.uLevels[UPG_DRONE] >= 10) ? rgb(getEvoColor(sim.save.equippedSkin)) : rgba(255, 255, 255);
        C2D_DrawTriangle(dx + ca * 4.4f, dy + sa * 4.4f, dCol,
                         dx - ca * 2.8f - sa * 2.8f, dy - sa * 2.8f + ca * 2.8f, rgba(200, 220, 255),
                         dx - ca * 2.8f + sa * 2.8f, dy - sa * 2.8f - ca * 2.8f, rgba(200, 220, 255), 0.27f);
    }

    // Enemies (layered glowing neon designs matching Windows version!)
    for (int i = 0; i < sim.enemyCount; ++i) {
        const Enemy& e = sim.enemies[i];
        float angToP = std::atan2(sim.player.y - e.y, sim.player.x - e.x);
        float anim = e.isBoss ? e.bossOrbitAngle : (static_cast<float>(sim.frames) * 0.05f + i * 0.7f);
        drawEnemyVisual(e.x + ox, e.y + oy, e.type, e.size, angToP, anim,
                        e.hitFlash > 0.0f, e.shielded, e.bossOrbitals, e.bossSubShields);
        // Mini HP bar above Void Sniper and high-HP damaged foes
        if (!e.isBoss && (e.type == ENEMY_VOID_CALLER || (e.hp < e.maxHp && e.maxHp >= 40.0f))) {
            float bw = e.size * 2.2f;
            float bx = e.x + ox - bw * 0.5f;
            float by = e.y + oy - e.size - 6.0f;
            float frac = std::max(0.0f, std::min(1.0f, e.hp / std::max(1.0f, e.maxHp)));
            C2D_DrawRectSolid(bx, by, 0.25f, bw, 2.5f, rgba(30, 8, 18));
            C2D_DrawRectSolid(bx, by, 0.26f, bw * frac, 2.5f, rgba(255, 80, 120));
        }
    }

    // Boss drones
    for (int i = 0; i < sim.bossDroneCount; ++i) {
        C2D_DrawCircleSolid(sim.bossDrones[i].x + ox, sim.bossDrones[i].y + oy, 0.22f, 4.0f, rgba(255, 60, 140));
    }

    // Bullets
    for (int i = 0; i < sim.bulletCount; ++i) {
        const Bullet& b = sim.bullets[i];
        C2D_DrawCircleSolid(b.x + ox, b.y + oy, 0.25f, b.size, rgb(b.color));
    }
    for (int i = 0; i < sim.enemyBulletCount; ++i) {
        const EnemyBullet& eb = sim.enemyBullets[i];
        C2D_DrawCircleSolid(eb.x + ox, eb.y + oy, 0.25f, eb.size, eb.fromSniper ? rgba(210, 60, 255) : rgba(255, 60, 80));
    }

    // Magnet upgrade: faint green dashed ring showing pull radius
    if (sim.uLevels[UPG_MAGNET] > 0 || sim.save.magLvl > 0) {
        float mr = std::min(sim.player.magnetRadius, 155.0f);
        int segs = 24;
        float rot = static_cast<float>(sim.frames) * 0.01f;
        for (int k = 0; k < segs; k += 2) {
            float a0 = rot + (kTwoPi / segs) * k;
            float a1 = rot + (kTwoPi / segs) * (k + 1);
            C2D_DrawLine(sim.player.x + ox + std::cos(a0) * mr,
                         sim.player.y + oy + std::sin(a0) * mr, rgba(60, 255, 130, 85),
                         sim.player.x + ox + std::cos(a1) * mr,
                         sim.player.y + oy + std::sin(a1) * mr, rgba(60, 255, 130, 85), 1.0f, 0.16f);
        }
    }

    // Regen upgrade: small angel-style wings flanking player ship
    if (sim.regenRate > 0.0f) {
        float px = sim.player.x + ox, py = sim.player.y + oy;
        float flap = std::sin(static_cast<float>(sim.frames) * 0.12f) * 2.0f;
        uint32_t wingCol = (sim.uLevels[UPG_NANO_REGEN] >= 10) ? rgba(255, 240, 150, 220) : rgba(200, 255, 230, 195);
        // Left wing
        C2D_DrawTriangle(px - 6.0f, py, wingCol,
                         px - 17.0f, py - 8.0f + flap, wingCol,
                         px - 14.0f, py + 4.0f + flap * 0.5f, rgba(255, 255, 255, 110), 0.27f);
        // Right wing
        C2D_DrawTriangle(px + 6.0f, py, wingCol,
                         px + 17.0f, py - 8.0f + flap, wingCol,
                         px + 14.0f, py + 4.0f + flap * 0.5f, rgba(255, 255, 255, 110), 0.27f);
    }

    // Plating/Shield upgrade: secondary hollow hexagon outline around player (thin neon blue, no fill!)
    if (sim.uLevels[UPG_PLATING] > 0 || sim.deflectorLevel > 0) {
        float px = sim.player.x + ox, py = sim.player.y + oy;
        float sr = 16.0f;
        float srot = sim.player.aimAngle;
        uint32_t shCol = (sim.uLevels[UPG_PLATING] >= 10 || sim.uLevels[UPG_PHALANX] >= 10)
                       ? rgb(getEvoColor(sim.save.equippedSkin), 205) : rgba(0, 220, 255, 195);
        for (int i = 0; i < 6; ++i) {
            float a0 = srot + (kTwoPi / 6.0f) * i;
            float a1 = srot + (kTwoPi / 6.0f) * ((i + 1) % 6);
            C2D_DrawLine(px + std::cos(a0) * sr, py + std::sin(a0) * sr, shCol,
                         px + std::cos(a1) * sr, py + std::sin(a1) * sr, shCol, 1.1f, 0.29f);
        }
    }

    // Player Ship
    if (sim.player.invulnTimer <= 0.0f || (sim.frames & 2) == 0) {
        drawShip(sim.player.x + ox, sim.player.y + oy, sim.player.aimAngle,
                 sim.save.equippedSkin, sim.save.equippedHat, 1.0f);
    }

    // Shockwaves
    for (int i = 0; i < sim.shockwaveCount; ++i) {
        const Shockwave& sw = sim.shockwaves[i];
        uint8_t a = static_cast<uint8_t>(180 * sw.life / std::max(1, sw.maxLife));
        C2D_DrawCircleSolid(sw.x + ox, sw.y + oy, 0.14f, sw.radius, rgb(sw.color, a / 3));
    }

    // Particles
    for (int i = 0; i < sim.particleCount; ++i) {
        const Particle& p = sim.particles[i];
        uint8_t a = static_cast<uint8_t>(255 * p.life / std::max(1, p.maxLife));
        C2D_DrawRectSolid(p.x + ox, p.y + oy, 0.31f, p.size, p.size, rgb(p.color, a));
    }

    // Floating Texts
    for (int i = 0; i < sim.floatingTextCount; ++i) {
        const FloatingText& ft = sim.floatingTexts[i];
        drawText(ft.x + ox, ft.y + oy, 0.34f, rgb(ft.color), ft.text, true);
    }

    // Top HUD Bar (XP + HP + LVL + Time)
    C2D_DrawRectSolid(0, 0, 0.4f, TOP_W, 18.0f, rgba(6, 10, 24, 210));
    float xpFrac = std::min(1.0f, static_cast<float>(sim.xp) / std::max<int32_t>(1, sim.nextXp));
    C2D_DrawRectSolid(0, 16.0f, 0.42f, TOP_W * xpFrac, 2.5f, rgba(0, 245, 255));
    float hpFrac = std::max(0.0f, std::min(1.0f, sim.hp / std::max(1.0f, sim.maxHp)));
    C2D_DrawRectSolid(6.0f, 5.0f, 0.42f, 92.0f, 7.0f, rgba(40, 12, 20));
    C2D_DrawRectSolid(6.0f, 5.0f, 0.43f, 92.0f * hpFrac, 7.0f, hpFrac > 0.35f ? rgba(0, 255, 160) : rgba(255, 34, 85));

    char buf[96];
    std::snprintf(buf, sizeof(buf), "LVL %d", sim.level);
    drawText(106.0f, 2.0f, 0.38f, rgba(0, 245, 255), buf);
    std::snprintf(buf, sizeof(buf), "K:%" PRId32 "  BITS:%" PRId32, sim.runKills, sim.runBits);
    drawText(176.0f, 2.0f, 0.38f, rgba(255, 220, 80), buf);
    int secs = static_cast<int>(sim.runTimeSec);
    std::snprintf(buf, sizeof(buf), "%02d:%02d%s", secs / 60, secs % 60, sim.fastForward ? " 4X" : "");
    drawText(394.0f, 2.0f, 0.38f, rgba(220, 240, 255), buf, false);

    // Boss HP Bar
    int bi = sim.getPrimaryBossIndex();
    if (bi >= 0) {
        const Enemy& boss = sim.enemies[bi];
        float bFrac = std::max(0.0f, std::min(1.0f, boss.hp / std::max(1.0f, boss.maxHp)));
        drawRectBorder(50.0f, 22.0f, 300.0f, 10.0f, 1.0f, rgba(30, 5, 12, 220), rgba(255, 34, 85));
        C2D_DrawRectSolid(51.0f, 23.0f, 0.44f, 298.0f * bFrac, 8.0f, rgba(255, 34, 85));
        std::snprintf(buf, sizeof(buf), "DREADNOUGHT T%d [%s]", boss.bossTier, boss.bossAbilText);
        drawText(200.0f, 21.0f, 0.28f, rgba(255, 240, 240), buf, true);
    }

    // Achievement Toast
    if (sim.toastAchIdx >= 0 && sim.toastTimer > 0) {
        drawRectBorder(80.0f, 204.0f, 240.0f, 28.0f, 1.5f, rgba(10, 20, 38, 240), rgba(255, 215, 0));
        drawText(200.0f, 207.0f, 0.30f, rgba(255, 215, 0), "ACHIEVEMENT UNLOCKED!", true);
        drawText(200.0f, 218.0f, 0.34f, rgba(255, 255, 255), kAchievements[sim.toastAchIdx].name, true);
    }
}

void Renderer3DS::renderBottomTitle(const GameSim& sim) {
    drawText(160.0f, 10.0f, 0.56f, rgba(0, 245, 255), "COMMAND CONSOLE", true);
    char buf[64];
    std::snprintf(buf, sizeof(buf), "BITS: %" PRId32 "   BEST: %" PRId32 "s", sim.save.bits, sim.save.statsMaxSurvive);
    drawText(160.0f, 30.0f, 0.38f, rgba(255, 220, 80), buf, true);

    // Arena mode switcher (cursor 0)
    drawFocusBox(24.0f, 48.0f, 272.0f, 26.0f, rgba(12, 22, 42), rgba(0, 245, 255), sim.menuCursor == 0, sim.frames);
    std::snprintf(buf, sizeof(buf), "<  MODE: %s  >", kModeNames[sim.mode]);
    drawText(160.0f, 54.0f, 0.42f, rgba(255, 255, 255), buf, true);

    // Play Button (cursor 1)
    drawFocusBox(24.0f, 82.0f, 272.0f, 38.0f, rgba(0, 80, 100), rgba(0, 245, 255), sim.menuCursor == 1, sim.frames);
    drawText(160.0f, 92.0f, 0.58f, rgba(255, 255, 255), "INITIALIZE DRIVE  [A]", true);

    // 2x2 Menu Grid (cursors 2..5)
    drawFocusBox(18.0f, 128.0f, 136.0f, 34.0f, rgba(18, 22, 40), rgba(180, 120, 255), sim.menuCursor == 2, sim.frames);
    drawText(86.0f, 139.0f, 0.42f, rgba(235, 220, 255), "WARDROBE", true);
    drawFocusBox(166.0f, 128.0f, 136.0f, 34.0f, rgba(18, 22, 40), rgba(255, 215, 0), sim.menuCursor == 3, sim.frames);
    drawText(234.0f, 139.0f, 0.42f, rgba(255, 240, 180), "RECORDS", true);
    drawFocusBox(18.0f, 168.0f, 136.0f, 34.0f, rgba(18, 22, 40), rgba(0, 220, 255), sim.menuCursor == 4, sim.frames);
    drawText(86.0f, 179.0f, 0.42f, rgba(190, 245, 255), "ARCHIVE", true);
    drawFocusBox(166.0f, 168.0f, 136.0f, 34.0f, rgba(18, 22, 40), rgba(255, 60, 100), sim.menuCursor == 5, sim.frames);
    drawText(234.0f, 179.0f, 0.42f, rgba(255, 190, 205), "BESTIARY", true);

    // Bottom utility strip (cursors 6..7)
    drawFocusBox(18.0f, 208.0f, 136.0f, 26.0f, rgba(10, 18, 30), rgba(0, 245, 255), sim.menuCursor == 6, sim.frames);
    drawText(86.0f, 214.0f, 0.34f, rgba(200, 240, 255), sim.autoStack ? "AUTO-STACK: ON" : "AUTO-STACK: OFF", true);
    drawFocusBox(166.0f, 208.0f, 136.0f, 26.0f, rgba(16, 26, 46), rgba(0, 245, 255), sim.menuCursor == 7, sim.frames);
    drawText(234.0f, 214.0f, 0.34f, rgba(180, 240, 255), "SAVES", true);
}

void Renderer3DS::renderBottomHud(const GameSim& sim) {
    char buf[64];
    drawText(160.0f, 8.0f, 0.50f, rgba(0, 245, 255), "TACTICAL READOUT", true);
    std::snprintf(buf, sizeof(buf), "HP: %.0f / %.0f   LVL: %d", sim.hp, sim.maxHp, sim.level);
    drawText(14.0f, 32.0f, 0.40f, rgba(230, 245, 255), buf);
    std::snprintf(buf, sizeof(buf), "KILLS: %" PRId32 "   BOSSES: %" PRId32, sim.runKills, sim.bossesDefeated);
    drawText(14.0f, 50.0f, 0.40f, rgba(255, 220, 80), buf);
    std::snprintf(buf, sizeof(buf), "MODE: %s   %s", kModeNames[sim.mode], sim.autoStack ? "[AUTO]" : "");
    drawText(14.0f, 68.0f, 0.36f, rgba(140, 220, 255), buf);

    // Active ability cooldown bars
    auto drawCdBar = [&](float y, const char* label, bool unlocked, int cd, int maxCd, uint32_t col) {
        drawRectBorder(14.0f, y, 292.0f, 22.0f, 1.0f, rgba(10, 16, 30), unlocked ? col : rgba(70, 75, 95));
        if (unlocked && maxCd > 0) {
            float ready = 1.0f - (static_cast<float>(cd) / static_cast<float>(maxCd));
            C2D_DrawRectSolid(15.0f, y + 1.0f, 0.05f, 290.0f * ready, 20.0f, rgba(0, 120, 150, 110));
        }
        drawText(22.0f, y + 4.0f, 0.36f, unlocked ? rgba(255, 255, 255) : rgba(120, 130, 150),
                 unlocked ? (cd == 0 ? label : "RECHARGING...") : "LOCKED (BUY IN META SHOP)");
    };
    drawCdBar(96.0f,  "VOID DASH  [R / Y]  READY", sim.save.unlockedDash != 0, sim.dashCd, 180, rgba(0, 245, 255));
    drawCdBar(124.0f, "CHRONO SLOW  [L / X]  READY", sim.save.unlockedSlow != 0, sim.slowCd, 900, rgba(180, 80, 255));
    drawCdBar(152.0f, "FEEDBACK NOVA  [ZR]  READY", sim.save.unlockedEmp != 0, sim.empCd, 1500, rgba(255, 215, 0));

    drawRectBorder(14.0f, 184.0f, 292.0f, 46.0f, 1.0f, rgba(8, 12, 24), rgba(0, 160, 200));
    drawText(160.0f, 190.0f, 0.32f, rgba(180, 230, 250), "L-STICK / D-PAD: MOVE   C-STICK: AIM", true);
    drawText(160.0f, 204.0f, 0.32f, rgba(180, 230, 250), "ZL: 4X SPEED   SELECT: AUTO-STACK   START: PAUSE", true);
    drawText(160.0f, 217.0f, 0.30f, rgba(255, 190, 80), "A: TELEPORT (WHEN THRUSTERS LVL 10+)", true);
}

void Renderer3DS::renderBottomLevelUp(const GameSim& sim) {
    drawText(160.0f, 10.0f, 0.56f, rgba(0, 245, 255), "SYSTEM UPGRADE", true);
    for (int i = 0; i < 3; ++i) {
        int id = sim.levelUpChoices[i];
        int curLvl = sim.uLevels[id];
        bool sel = (sim.levelUpCursor == i);
        float y = 38.0f + i * 64.0f;
        uint32_t border = (curLvl == 9 && kUpgrades[id].hasEvo) ? rgb(getEvoColor(sim.save.equippedSkin))
                        : (sel ? rgba(0, 245, 255) : rgba(70, 100, 140));
        drawFocusBox(14.0f, y, 292.0f, 56.0f, rgba(12, 22, 42), border, sel, sim.frames);
        char title[64];
        std::snprintf(title, sizeof(title), "%s  (LVL %d -> %d)", kUpgrades[id].shortName, curLvl, curLvl + 1);
        drawText(24.0f, y + 8.0f, 0.44f, border, title);
        drawText(24.0f, y + 29.0f, 0.34f, rgba(220, 235, 250),
                 (curLvl == 9 && kUpgrades[id].hasEvo) ? kUpgrades[id].evoDesc : kUpgrades[id].desc);
    }
}

void Renderer3DS::renderBottomPaused(const GameSim& sim) {
    drawText(160.0f, 20.0f, 0.62f, rgba(0, 245, 255), "PAUSED", true);
    drawFocusBox(36.0f, 60.0f, 248.0f, 42.0f, rgba(10, 40, 58), rgba(0, 245, 255), sim.pauseCursor == 0, sim.frames);
    drawText(160.0f, 73.0f, 0.50f, rgba(255, 255, 255), "RESUME  [START]", true);
    drawFocusBox(36.0f, 112.0f, 248.0f, 42.0f, rgba(16, 24, 42), rgba(255, 215, 0), sim.pauseCursor == 1, sim.frames);
    drawText(160.0f, 125.0f, 0.44f, rgba(255, 235, 180), sim.autoStack ? "AUTO-STACK: ON" : "AUTO-STACK: OFF", true);
    drawFocusBox(36.0f, 164.0f, 248.0f, 42.0f, rgba(42, 12, 20), rgba(255, 34, 85), sim.pauseCursor == 2, sim.frames);
    drawText(160.0f, 177.0f, 0.46f, rgba(255, 200, 210), "END RUN / SHOP", true);
}

void Renderer3DS::renderBottomGameOver(const GameSim& sim) {
    drawText(160.0f, 6.0f, 0.56f, rgba(255, 34, 85), "HULL BREACHED", true);
    char buf[64];
    std::snprintf(buf, sizeof(buf), "BITS: %" PRId32 "   RUN: +%" PRId32 "   KILLS: %" PRId32, sim.save.bits, sim.runBits, sim.runKills);
    drawText(160.0f, 27.0f, 0.36f, rgba(255, 220, 80), buf, true);

    auto btn = [&](int id, float x, float y, float w, const char* lbl, int32_t cost, uint32_t col) {
        drawFocusBox(x, y, w, 34.0f, rgba(14, 20, 36), col, sim.shopCursor == id, sim.frames);
        drawText(x + w * 0.5f, y + 4.0f, 0.32f, rgba(255, 255, 255), lbl, true);
        char cb[32];
        std::snprintf(cb, sizeof(cb), "%" PRId32 " B", cost);
        drawText(x + w * 0.5f, y + 18.0f, 0.30f, sim.save.bits >= cost ? rgba(0, 255, 160) : rgba(255, 80, 100), cb, true);
    };
    btn(0, 8.0f,   48.0f, 98.0f, "HULL+", getMetaCost(sim.save.hpLvl, 10),   rgba(0, 245, 255));
    btn(1, 111.0f, 48.0f, 98.0f, "SPD+",  getMetaCost(sim.save.spdLvl, 10),  rgba(0, 245, 255));
    btn(2, 214.0f, 48.0f, 98.0f, "RATE+", getMetaCost(sim.save.rateLvl, 10), rgba(0, 245, 255));
    btn(3, 8.0f,   88.0f, 148.0f, "BIT MULT+", getMetaCost(sim.save.bitLvl, 30), rgba(255, 190, 40));
    btn(4, 164.0f, 88.0f, 148.0f, "MAGNET+",   getMetaCost(sim.save.magLvl, 25), rgba(180, 80, 255));

    btn(5, 8.0f,   130.0f, 98.0f, sim.save.unlockedDash ? "DASH OK" : "DASH", 1000, rgba(0, 245, 255));
    btn(6, 111.0f, 130.0f, 98.0f, sim.save.unlockedSlow ? "SLOW OK" : "SLOW", 250000, rgba(180, 80, 255));
    btn(7, 214.0f, 130.0f, 98.0f, sim.save.unlockedEmp  ? "NOVA OK" : "NOVA", 500000, rgba(255, 215, 0));

    drawFocusBox(8.0f, 178.0f, 148.0f, 44.0f, rgba(0, 80, 100), rgba(0, 245, 255), sim.shopCursor == 8, sim.frames);
    drawText(82.0f, 192.0f, 0.48f, rgba(255, 255, 255), "RETRY [START]", true);
    drawFocusBox(164.0f, 178.0f, 148.0f, 44.0f, rgba(18, 22, 40), rgba(180, 200, 230), sim.shopCursor == 9, sim.frames);
    drawText(238.0f, 192.0f, 0.48f, rgba(220, 235, 255), "TITLE  [B]", true);
}

void Renderer3DS::renderBottomWardrobe(const GameSim& sim) {
    drawRectBorder(8.0f, 6.0f, 94.0f, 26.0f, 1.5f, sim.wardrobeTab == 0 ? rgba(0, 80, 110) : rgba(14, 20, 34), rgba(0, 245, 255));
    drawText(55.0f, 12.0f, 0.38f, rgba(255,255,255), "SKINS", true);
    drawRectBorder(108.0f, 6.0f, 94.0f, 26.0f, 1.5f, sim.wardrobeTab == 1 ? rgba(90, 30, 120) : rgba(14, 20, 34), rgba(180, 80, 255));
    drawText(155.0f, 12.0f, 0.38f, rgba(255,255,255), "HATS", true);
    drawRectBorder(218.0f, 6.0f, 94.0f, 26.0f, 1.5f, rgba(35, 14, 22), rgba(255, 60, 100));
    drawText(265.0f, 12.0f, 0.38f, rgba(255,255,255), "BACK [B]", true);

    int total = (sim.wardrobeTab == 0) ? NUM_SKINS : NUM_HATS;
    for (int i = 0; i < 5; ++i) {
        int idx = sim.wardrobeScroll + i;
        if (idx >= total) break;
        float y = 42.0f + i * 36.0f;
        bool owned = (sim.wardrobeTab == 0) ? ((sim.save.unlockedSkinsMask & (1u << idx)) != 0)
                                            : ((sim.save.unlockedHatsMask & (1u << idx)) != 0);
        bool eq = (sim.wardrobeTab == 0) ? (sim.save.equippedSkin == idx) : (sim.save.equippedHat == idx);
        drawFocusBox(12.0f, y, 296.0f, 32.0f, rgba(12, 20, 36), eq ? rgba(0, 255, 160) : rgba(70, 95, 130), sim.wardrobeCursor == idx, sim.frames);
        const char* name = (sim.wardrobeTab == 0) ? kSkins[idx].name : kHats[idx].name;
        int32_t cost = (sim.wardrobeTab == 0) ? kSkins[idx].cost : kHats[idx].cost;
        drawText(22.0f, y + 9.0f, 0.40f, rgba(255, 255, 255), name);
        char status[32];
        if (eq) std::snprintf(status, sizeof(status), "EQUIPPED");
        else if (owned) std::snprintf(status, sizeof(status), "EQUIP");
        else std::snprintf(status, sizeof(status), "%" PRId32 " B", cost);
        drawText(220.0f, y + 9.0f, 0.36f, eq ? rgba(0, 255, 160) : (owned ? rgba(0, 245, 255) : rgba(255, 215, 80)), status);
    }
    drawText(160.0f, 224.0f, 0.30f, rgba(160, 200, 225), "D-PAD UP/DN: SCROLL   L/R: TAB   TAP: EQUIP/BUY", true);
}

void Renderer3DS::renderBottomAchievements(const GameSim& sim) {
    drawRectBorder(220.0f, 6.0f, 92.0f, 24.0f, 1.0f, rgba(35, 14, 22), rgba(255, 60, 100));
    drawText(266.0f, 11.0f, 0.34f, rgba(255, 255, 255), "BACK [B]", true);
    drawText(12.0f, 10.0f, 0.46f, rgba(255, 215, 0), "SERVICE RECORDS");
    for (int i = 0; i < 5; ++i) {
        int idx = sim.achScroll + i;
        if (idx >= NUM_ACHIEVEMENTS) break;
        bool done = (sim.save.achMask & (1u << idx)) != 0;
        float y = 40.0f + i * 38.0f;
        drawRectBorder(12.0f, y, 296.0f, 34.0f, 1.0f, rgba(12, 20, 36), done ? rgba(0, 255, 160) : rgba(80, 90, 120));
        drawText(20.0f, y + 3.0f, 0.36f, done ? rgba(0, 255, 160) : rgba(255, 255, 255), kAchievements[idx].name);
        drawText(20.0f, y + 18.0f, 0.30f, rgba(180, 210, 235), kAchievements[idx].desc);
    }
}

void Renderer3DS::renderBottomArchive(const GameSim& sim) {
    drawRectBorder(220.0f, 6.0f, 92.0f, 24.0f, 1.0f, rgba(35, 14, 22), rgba(255, 60, 100));
    drawText(266.0f, 11.0f, 0.34f, rgba(255, 255, 255), "BACK [B]", true);
    drawText(12.0f, 10.0f, 0.46f, rgba(0, 245, 255), "ABILITY ARCHIVE");
    const UpgradeDef& u = kUpgrades[sim.archiveCursor];
    char hdr[64];
    std::snprintf(hdr, sizeof(hdr), "[%d/%d] %s", sim.archiveCursor + 1, NUM_UPGRADES, u.fullName);
    drawRectBorder(14.0f, 44.0f, 292.0f, 150.0f, 1.5f, rgba(12, 22, 42), rgba(0, 245, 255));
    drawText(24.0f, 58.0f, 0.44f, rgba(0, 245, 255), hdr);
    int reqBoss = GameSim::getUpgradeUnlockBoss(sim.archiveCursor);
    char unlockBuf[64];
    if (reqBoss == 0) std::snprintf(unlockBuf, sizeof(unlockBuf), "STATUS: AVAILABLE FROM LVL 1");
    else std::snprintf(unlockBuf, sizeof(unlockBuf), "UNLOCKS AFTER BOSS #%d", reqBoss);
    drawText(24.0f, 78.0f, 0.33f, reqBoss == 0 ? rgba(0, 255, 160) : rgba(255, 190, 60), unlockBuf);
    drawText(24.0f, 98.0f, 0.38f, rgba(235, 245, 255), u.desc);
    drawText(24.0f, 128.0f, 0.36f, rgba(255, 200, 60), u.hasEvo ? "LVL 10 EVOLUTION:" : "NO EVOLUTION");
    if (u.hasEvo) drawText(24.0f, 148.0f, 0.36f, rgba(255, 235, 180), u.evoDesc);
    drawText(160.0f, 212.0f, 0.32f, rgba(160, 200, 225), "D-PAD UP / DOWN TO BROWSE", true);
}

void Renderer3DS::renderBottomBestiary(const GameSim& sim) {
    drawRectBorder(220.0f, 6.0f, 92.0f, 24.0f, 1.0f, rgba(35, 14, 22), rgba(255, 60, 100));
    drawText(266.0f, 11.0f, 0.34f, rgba(255, 255, 255), "BACK [B]", true);
    drawText(12.0f, 10.0f, 0.46f, rgba(255, 60, 100), "THREAT DATABASE");
    int idx = sim.bestiaryCursor;
    if (idx < 0 || idx >= NUM_BESTIARY) idx = 0;
    uint32_t kills = sim.save.enemyKills[idx];
    bool unlocked = (kills > 0);
    if (!unlocked) {
        drawRectBorder(14.0f, 44.0f, 292.0f, 150.0f, 1.5f, rgba(18, 12, 22), rgba(110, 60, 85));
        C2D_DrawCircleSolid(266.0f, 88.0f, 0.22f, 18.0f, rgba(28, 20, 34));
        drawText(266.0f, 77.0f, 0.65f, rgba(160, 100, 130), "?", true);
        char hdr[48];
        std::snprintf(hdr, sizeof(hdr), "[%d/%d] ???", idx + 1, NUM_BESTIARY);
        drawText(24.0f, 58.0f, 0.48f, rgba(190, 130, 155), hdr);
        drawText(24.0f, 92.0f, 0.36f, rgba(255, 140, 160), "LOCKED - DEFEAT TO UNLOCK");
        drawText(24.0f, 126.0f, 0.34f, rgba(170, 155, 185), "Destroy at least 1 on this save slot.");
        drawText(160.0f, 212.0f, 0.32f, rgba(160, 200, 225), "D-PAD UP / DOWN TO BROWSE", true);
        return;
    }
    const BestiaryDef& b = kBestiary[idx];
    drawRectBorder(14.0f, 44.0f, 292.0f, 150.0f, 1.5f, rgba(22, 12, 26), rgb(b.color));
    drawEnemyVisual(266.0f, 88.0f, idx, 16.0f, -1.57f, static_cast<float>(sim.frames) * 0.04f, false, idx == ENEMY_AEGIS, idx == ENEMY_DREADNOUGHT ? 3 : 0, idx == ENEMY_DREADNOUGHT ? 2 : 0);
    drawText(24.0f, 58.0f, 0.48f, rgb(b.color), b.name);
    char stats[64];
    std::snprintf(stats, sizeof(stats), "HP: %s   SPD: %s   AI: %s", b.hpLabel, b.spdLabel, b.behLabel);
    drawText(24.0f, 88.0f, 0.34f, rgba(255, 220, 160), stats);
    char kbuf[48];
    std::snprintf(kbuf, sizeof(kbuf), "DEFEATED: %" PRIu32, kills);
    drawText(24.0f, 108.0f, 0.33f, rgba(0, 255, 160), kbuf);
    drawText(24.0f, 132.0f, 0.36f, rgba(235, 240, 255), b.desc);
    drawText(160.0f, 212.0f, 0.32f, rgba(160, 200, 225), "D-PAD UP / DOWN TO BROWSE", true);
}


void Renderer3DS::renderBottomSaves(const GameSim& sim) {
    drawRectBorder(220.0f, 6.0f, 92.0f, 24.0f, 1.0f, rgba(35, 14, 22), rgba(255, 60, 100));
    drawText(266.0f, 11.0f, 0.34f, rgba(255, 255, 255), "BACK [B]", true);
    drawText(12.0f, 10.0f, 0.46f, rgba(0, 245, 255), "SAVE SLOTS");

    for (int i = 0; i < 3; ++i) {
        const SaveData& sd = sim.slotPreviews[i];
        bool sel = (sim.saveSlotCursor == i);
        bool active = (sim.activeSlot == i);
        float y = 44.0f + i * 50.0f;
        uint32_t border = active ? rgba(0, 255, 160) : rgba(70, 100, 140);
        drawFocusBox(12.0f, y, 206.0f, 44.0f, rgba(12, 22, 42), border, sel, sim.frames);

        char tbuf[48];
        std::snprintf(tbuf, sizeof(tbuf), "SLOT %d%s", i + 1, active ? "  [ACTIVE]" : "");
        drawText(22.0f, y + 6.0f, 0.40f, active ? rgba(0, 255, 160) : rgba(255, 255, 255), tbuf);

        char sbuf[64];
        std::snprintf(sbuf, sizeof(sbuf), "BITS:%" PRId32 "  BEST:%" PRId32 "s  K:%" PRId32,
                      sd.bits, sd.statsMaxSurvive, sd.statsKills);
        drawText(22.0f, y + 24.0f, 0.30f, rgba(200, 225, 245), sbuf);

        bool confirm = (sim.confirmDeleteSlot == i);
        drawRectBorder(224.0f, y, 84.0f, 44.0f, 1.5f, confirm ? rgba(130, 18, 30) : rgba(42, 12, 20),
                       confirm ? rgba(255, 220, 60) : rgba(255, 60, 90));
        drawText(266.0f, y + 16.0f, 0.32f, rgba(255, 220, 220), confirm ? "CONFIRM?" : "DELETE", true);
    }

    drawRectBorder(12.0f, 200.0f, 144.0f, 30.0f, 1.2f, rgba(10, 40, 58), rgba(0, 245, 255));
    drawText(84.0f, 208.0f, 0.36f, rgba(255, 255, 255), "LOAD [A]", true);
    drawRectBorder(164.0f, 200.0f, 144.0f, 30.0f, 1.2f, rgba(42, 12, 20), rgba(255, 60, 90));
    drawText(236.0f, 208.0f, 0.36f, rgba(255, 200, 210),
             sim.confirmDeleteSlot == sim.saveSlotCursor ? "CONFIRM [X]" : "DELETE [X]", true);
}

void Renderer3DS::renderBottom(const GameSim& sim) {
    C2D_TargetClear(botTarget, rgba(6, 9, 20));
    C2D_SceneBegin(botTarget);

    switch (sim.state) {
        case STATE_TITLE:        renderBottomTitle(sim); break;
        case STATE_PLAYING:      renderBottomHud(sim); break;
        case STATE_LEVELUP:      renderBottomLevelUp(sim); break;
        case STATE_PAUSED:       renderBottomPaused(sim); break;
        case STATE_GAMEOVER:     renderBottomGameOver(sim); break;
        case STATE_WARDROBE:     renderBottomWardrobe(sim); break;
        case STATE_ACHIEVEMENTS: renderBottomAchievements(sim); break;
        case STATE_ARCHIVE:      renderBottomArchive(sim); break;
        case STATE_BESTIARY:     renderBottomBestiary(sim); break;
        case STATE_SAVES:        renderBottomSaves(sim); break;
    }
}

void Renderer3DS::render(const GameSim& sim) {
    if (!topTarget || !botTarget || !textBuf) return;
    // CRITICAL 3DS RULE: Clear dynamic text buffer every single frame!
    C2D_TextBufClear(textBuf);
    C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
    renderTop(sim);
    renderBottom(sim);
    C3D_FrameEnd(0);
}

} // namespace ns
