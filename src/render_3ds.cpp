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

static void drawLineRing(float cx, float cy, float rx, float ry, int segs, float thickness, uint32_t col, float z) {
    for (int i = 0; i < segs; ++i) {
        float a0 = (kTwoPi / static_cast<float>(segs)) * i;
        float a1 = (kTwoPi / static_cast<float>(segs)) * (i + 1);
        C2D_DrawLine(cx + std::cos(a0) * rx, cy + std::sin(a0) * ry, col,
                     cx + std::cos(a1) * rx, cy + std::sin(a1) * ry, col, thickness, z);
    }
}

static void drawHat(float sx, float sy, int hatIdx, float scale) {
    if (hatIdx <= 0 || hatIdx >= NUM_HATS) return;
    // Anchor snugly on the top rim of the hexagon ship (hexR = 8.5f * scale)
    const float hx = sx;
    const float hy = sy - 7.3f * scale;
    const float s = scale;

    auto line = [&](float x0, float y0, float x1, float y1, float w, uint32_t col, float z = 0.38f) {
        C2D_DrawLine(hx + x0 * s, hy + y0 * s, col, hx + x1 * s, hy + y1 * s, col, w * s, z);
    };
    auto rect = [&](float x, float y, float w, float h, uint32_t col, float z = 0.35f) {
        C2D_DrawRectSolid(hx + x * s, hy + y * s, z, w * s, h * s, col);
    };
    auto tri = [&](float x0, float y0, float x1, float y1, float x2, float y2, uint32_t c0, uint32_t c1, uint32_t c2, float z = 0.35f) {
        C2D_DrawTriangle(hx + x0 * s, hy + y0 * s, c0,
                         hx + x1 * s, hy + y1 * s, c1,
                         hx + x2 * s, hy + y2 * s, c2, z);
    };
    auto circ = [&](float x, float y, float r, uint32_t col, float z = 0.35f) {
        C2D_DrawCircleSolid(hx + x * s, hy + y * s, z, r * s, col);
    };
    auto quad = [&](float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3,
                    uint32_t c0, uint32_t c1, uint32_t c2, uint32_t c3, float z = 0.35f) {
        C2D_DrawTriangle(hx + x0 * s, hy + y0 * s, c0, hx + x1 * s, hy + y1 * s, c1, hx + x2 * s, hy + y2 * s, c2, z);
        C2D_DrawTriangle(hx + x0 * s, hy + y0 * s, c0, hx + x2 * s, hy + y2 * s, c2, hx + x3 * s, hy + y3 * s, c3, z);
    };

    switch (hatIdx) {
        case 1: { // Retro Top Hat: flared crown, shaded charcoal body, cyan ribbon & gold buckle
            // Tapered crown
            quad(-5.2f, -8.8f,  5.2f, -8.8f,  4.4f, -0.5f, -4.4f, -0.5f,
                 rgba(48, 52, 68), rgba(22, 24, 34), rgba(18, 20, 28), rgba(40, 44, 58), 0.35f);
            // Highlight stripe on left side of crown
            quad(-3.8f, -8.4f, -1.8f, -8.4f, -1.6f, -2.5f, -3.2f, -2.5f,
                 rgba(120, 130, 160, 140), rgba(70, 80, 100, 60), rgba(60, 70, 90, 40), rgba(110, 120, 150, 110), 0.36f);
            // Glowing cyan silk ribbon band + tiny gold buckle
            rect(-4.55f, -2.8f, 9.1f, 2.0f, rgba(0, 225, 255), 0.37f);
            rect(-1.2f, -2.9f, 2.4f, 2.2f, rgba(255, 215, 60), 0.38f);
            rect(-0.5f, -2.3f, 1.0f, 1.0f, rgba(24, 26, 36), 0.39f);
            // Wide brim with slight sheen & crisp outline
            rect(-7.8f, -0.8f, 15.6f, 2.1f, rgba(26, 28, 38), 0.36f);
            line(-7.8f, -0.8f,  7.8f, -0.8f, 0.7f, rgba(160, 175, 205), 0.38f);
            line(-7.8f,  1.3f,  7.8f,  1.3f, 0.7f, rgba(90, 100, 130), 0.38f);
            // Crown outline
            line(-5.2f, -8.8f,  5.2f, -8.8f, 0.7f, rgba(145, 160, 190), 0.38f);
            line(-5.2f, -8.8f, -4.4f, -0.8f, 0.7f, rgba(130, 145, 175), 0.38f);
            line( 5.2f, -8.8f,  4.4f, -0.8f, 0.7f, rgba(100, 115, 140), 0.38f);
            break;
        }
        case 2: { // Pirate Captain: curved tricorne, gold braid trim, skull emblem & red feather plume
            // Red feather plume curving left-up
            tri(-6.5f, -1.5f, -9.8f, -6.5f, -5.2f, -4.8f, rgba(200, 20, 50), rgba(255, 70, 95), rgba(235, 35, 65), 0.34f);
            tri(-9.8f, -6.5f, -8.0f, -8.5f, -5.8f, -5.2f, rgba(255, 80, 100), rgba(255, 150, 160), rgba(210, 25, 50), 0.34f);
            // Main tricorne silhouette (dark navy/charcoal with arched wings)
            tri(-9.2f,  0.4f, -4.2f, -4.6f,  0.0f,  0.9f, rgba(24, 20, 32), rgba(44, 38, 56), rgba(20, 16, 28), 0.35f);
            tri( 9.2f,  0.4f,  4.2f, -4.6f,  0.0f,  0.9f, rgba(20, 16, 28), rgba(38, 32, 48), rgba(16, 14, 24), 0.35f);
            tri(-4.2f, -4.6f,  0.0f, -6.2f,  4.2f, -4.6f, rgba(44, 38, 56), rgba(56, 48, 70), rgba(38, 32, 48), 0.35f);
            tri(-4.2f, -4.6f,  4.2f, -4.6f,  0.0f,  0.9f, rgba(36, 30, 48), rgba(30, 24, 40), rgba(18, 15, 26), 0.35f);
            // Gold braid trim
            line(-9.2f,  0.4f, -4.2f, -4.6f, 0.9f, rgba(255, 215, 60), 0.37f);
            line(-4.2f, -4.6f,  0.0f, -6.2f, 0.9f, rgba(255, 235, 110), 0.37f);
            line( 0.0f, -6.2f,  4.2f, -4.6f, 0.9f, rgba(255, 235, 110), 0.37f);
            line( 4.2f, -4.6f,  9.2f,  0.4f, 0.9f, rgba(255, 215, 60), 0.37f);
            line(-9.2f,  0.4f,  9.2f,  0.4f, 0.8f, rgba(220, 175, 40), 0.37f);
            // Tiny crisp skull emblem + crossed bones
            line(-2.2f, -0.8f,  2.2f, -3.2f, 0.65f, rgba(245, 245, 250), 0.38f);
            line( 2.2f, -0.8f, -2.2f, -3.2f, 0.65f, rgba(245, 245, 250), 0.38f);
            circ(0.0f, -2.4f, 1.55f, rgba(250, 250, 255), 0.39f);
            circ(-0.55f, -2.5f, 0.38f, rgba(24, 20, 32), 0.40f);
            circ( 0.55f, -2.5f, 0.38f, rgba(24, 20, 32), 0.40f);
            break;
        }
        case 3: { // Viking Helm: riveted steel dome, nose guard, brass sockets & curved ivory horns
            // Left horn (2-segment curve)
            tri(-4.5f, -1.2f, -9.2f, -4.2f, -4.2f, -3.4f, rgba(235, 225, 195), rgba(255, 252, 235), rgba(215, 200, 170), 0.34f);
            tri(-9.2f, -4.2f, -8.8f, -8.4f, -6.5f, -4.6f, rgba(245, 238, 215), rgba(190, 175, 145), rgba(255, 255, 240), 0.34f);
            // Right horn (2-segment curve)
            tri( 4.5f, -1.2f,  9.2f, -4.2f,  4.2f, -3.4f, rgba(235, 225, 195), rgba(255, 252, 235), rgba(215, 200, 170), 0.34f);
            tri( 9.2f, -4.2f,  8.8f, -8.4f,  6.5f, -4.6f, rgba(245, 238, 215), rgba(190, 175, 145), rgba(255, 255, 240), 0.34f);
            // Horn sockets
            circ(-4.8f, -2.4f, 1.4f, rgba(195, 155, 70), 0.36f);
            circ( 4.8f, -2.4f, 1.4f, rgba(195, 155, 70), 0.36f);
            // Brushed steel dome
            circ(0.0f, -0.6f, 5.4f, rgba(125, 138, 156), 0.35f);
            circ(-1.0f, -1.8f, 3.6f, rgba(175, 190, 210), 0.36f);
            // Flat iron brow band + rivets + nose guard
            rect(-5.9f, -1.2f, 11.8f, 2.2f, rgba(72, 82, 98), 0.37f);
            line(-5.9f, -1.2f, 5.9f, -1.2f, 0.65f, rgba(205, 220, 235), 0.38f);
            circ(-3.6f, -0.1f, 0.55f, rgba(220, 230, 245), 0.39f);
            circ( 3.6f, -0.1f, 0.55f, rgba(220, 230, 245), 0.39f);
            rect(-0.8f, -5.8f, 1.6f, 7.2f, rgba(95, 108, 126), 0.38f);
            circ(0.0f, -0.1f, 0.6f, rgba(240, 210, 120), 0.39f);
            break;
        }
        case 4: { // Neko Visor: dark cyber headband, tall outlined cat ears w/ pastel pink inner & cyan brow bar
            // Left outer & inner ear
            tri(-6.8f, -0.2f, -5.0f, -8.2f, -1.2f, -0.2f, rgba(32, 24, 48), rgba(255, 80, 200), rgba(32, 24, 48), 0.35f);
            tri(-5.6f, -1.0f, -4.8f, -6.2f, -2.5f, -1.0f, rgba(255, 120, 210), rgba(255, 215, 245), rgba(255, 120, 210), 0.36f);
            line(-6.8f, -0.2f, -5.0f, -8.2f, 0.75f, rgba(255, 100, 215), 0.38f);
            line(-5.0f, -8.2f, -1.2f, -0.2f, 0.75f, rgba(255, 100, 215), 0.38f);
            // Right outer & inner ear
            tri( 1.2f, -0.2f,  5.0f, -8.2f,  6.8f, -0.2f, rgba(32, 24, 48), rgba(255, 80, 200), rgba(32, 24, 48), 0.35f);
            tri( 2.5f, -1.0f,  4.8f, -6.2f,  5.6f, -1.0f, rgba(255, 120, 210), rgba(255, 215, 245), rgba(255, 120, 210), 0.36f);
            line( 1.2f, -0.2f,  5.0f, -8.2f, 0.75f, rgba(255, 100, 215), 0.38f);
            line( 5.0f, -8.2f,  6.8f, -0.2f, 0.75f, rgba(255, 100, 215), 0.38f);
            // Headband + glowing cyan cyber visor accent
            rect(-6.8f, -0.9f, 13.6f, 2.0f, rgba(28, 22, 44), 0.37f);
            line(-5.8f,  0.1f,  5.8f,  0.1f, 0.85f, rgba(0, 245, 255), 0.39f);
            break;
        }
        case 5: { // Star Wizard: wide floppy indigo brim, crooked tall cone, gold belt & twinkling stars
            // Crooked tall cone (2 segments bending right at tip)
            tri(-5.4f, -0.8f, -0.8f, -8.5f,  5.4f, -0.8f, rgba(44, 28, 130), rgba(92, 56, 220), rgba(32, 18, 96), 0.35f);
            tri(-0.8f, -8.5f,  4.8f, -11.4f, 3.2f, -5.2f, rgba(92, 56, 220), rgba(145, 95, 255), rgba(48, 30, 145), 0.35f);
            // Gold belt band
            rect(-5.1f, -2.1f, 10.2f, 1.5f, rgba(255, 210, 60), 0.37f);
            // Wide floppy brim
            rect(-8.8f, -0.7f, 17.6f, 1.9f, rgba(40, 26, 120), 0.36f);
            line(-8.8f, -0.7f,  8.8f, -0.7f, 0.7f, rgba(165, 115, 255), 0.38f);
            line(-8.8f,  1.2f,  8.8f,  1.2f, 0.7f, rgba(95, 65, 195), 0.38f);
            // Cone outline
            line(-5.4f, -0.8f, -0.8f, -8.5f, 0.65f, rgba(160, 115, 255), 0.38f);
            line(-0.8f, -8.5f,  4.8f, -11.4f, 0.65f, rgba(195, 155, 255), 0.38f);
            // 3 tiny golden star glints
            circ(-1.4f, -4.6f, 0.9f, rgba(255, 235, 100), 0.39f);
            circ( 1.6f, -6.2f, 0.75f, rgba(255, 245, 150), 0.39f);
            circ( 4.2f, -10.8f, 0.85f, rgba(255, 245, 130), 0.39f);
            break;
        }
        case 6: { // Sous Chef: pleated white toque band + lush layered puff crown
            // Band with subtle pleats
            rect(-5.2f, -2.8f, 10.4f, 3.8f, rgba(232, 238, 248), 0.36f);
            line(-3.2f, -2.6f, -3.2f,  0.8f, 0.55f, rgba(185, 198, 220), 0.37f);
            line(-1.1f, -2.6f, -1.1f,  0.8f, 0.55f, rgba(185, 198, 220), 0.37f);
            line( 1.1f, -2.6f,  1.1f,  0.8f, 0.55f, rgba(185, 198, 220), 0.37f);
            line( 3.2f, -2.6f,  3.2f,  0.8f, 0.55f, rgba(185, 198, 220), 0.37f);
            line(-5.2f,  1.0f,  5.2f,  1.0f, 0.75f, rgba(160, 175, 200), 0.38f);
            // Layered cloud puffs (cool shading underneath, crisp white tops)
            circ(-4.2f, -4.6f, 3.2f, rgba(215, 225, 242), 0.34f);
            circ( 4.2f, -4.6f, 3.2f, rgba(215, 225, 242), 0.34f);
            circ( 0.0f, -6.2f, 4.1f, rgba(228, 236, 250), 0.34f);
            circ(-2.2f, -6.4f, 3.3f, rgba(255, 255, 255), 0.35f);
            circ( 2.2f, -6.2f, 3.2f, rgba(252, 253, 255), 0.35f);
            circ( 0.0f, -7.2f, 3.4f, rgba(255, 255, 255), 0.35f);
            break;
        }
        case 7: { // Space Sombrero: wide fiesta-embroidered upturned brim + rounded serape crown
            // Tapered rounded crown
            quad(-3.0f, -5.8f,  3.0f, -5.8f,  4.4f, -0.5f, -4.4f, -0.5f,
                 rgba(255, 195, 55), rgba(225, 150, 25), rgba(210, 135, 20), rgba(245, 180, 45), 0.35f);
            circ(0.0f, -5.6f, 3.0f, rgba(255, 205, 70), 0.35f);
            // Crimson serape crown band + gold trim
            rect(-4.1f, -2.5f, 8.2f, 1.5f, rgba(235, 45, 85), 0.37f);
            line(-4.0f, -2.5f, 4.0f, -2.5f, 0.55f, rgba(0, 245, 255), 0.38f);
            // Sweeping wide upturned brim
            rect(-10.2f, -0.7f, 20.4f, 2.2f, rgba(245, 175, 40), 0.36f);
            tri(-10.2f, -0.7f, -11.4f, -2.4f, -8.5f, -0.7f, rgba(245, 175, 40), rgba(255, 215, 85), rgba(235, 160, 30), 0.36f);
            tri( 10.2f, -0.7f,  11.4f, -2.4f,  8.5f, -0.7f, rgba(245, 175, 40), rgba(255, 215, 85), rgba(235, 160, 30), 0.36f);
            line(-11.4f, -2.4f, -10.2f, 1.5f, 0.7f, rgba(160, 95, 10), 0.38f);
            line( 11.4f, -2.4f,  10.2f, 1.5f, 0.7f, rgba(160, 95, 10), 0.38f);
            // Fiesta embroidery dots along brim
            for (int i = -4; i <= 4; ++i) {
                uint32_t dc = (i % 2 == 0) ? rgba(255, 40, 90) : rgba(0, 245, 200);
                circ(i * 2.1f, 0.4f, 0.7f, dc, 0.39f);
            }
            break;
        }
        case 8: { // Propeller Beanie: retro multi-panel dome, ribbed cuff & crisp spinning twin blades
            // Multi-panel dome (left red, center yellow/green, right cyan)
            tri(-5.2f, -0.6f, -1.8f, -5.8f,  0.0f, -0.6f, rgba(255, 65, 85), rgba(255, 110, 120), rgba(220, 40, 60), 0.35f);
            tri(-1.8f, -5.8f,  1.8f, -5.8f,  0.0f, -0.6f, rgba(255, 220, 50), rgba(255, 240, 110), rgba(230, 190, 30), 0.35f);
            tri( 0.0f, -0.6f,  1.8f, -5.8f,  5.2f, -0.6f, rgba(0, 200, 255), rgba(100, 235, 255), rgba(0, 165, 220), 0.35f);
            // Snug folded navy cuff
            rect(-5.6f, -0.8f, 11.2f, 2.0f, rgba(35, 65, 130), 0.37f);
            line(-5.6f, -0.8f,  5.6f, -0.8f, 0.65f, rgba(120, 165, 245), 0.38f);
            // Propeller shaft, hub & angled bright blades with motion arcs
            line(0.0f, -5.8f, 0.0f, -8.2f, 0.9f, rgba(210, 220, 235), 0.37f);
            tri(0.0f, -8.2f, -7.8f, -9.6f, -6.8f, -7.0f, rgba(255, 235, 80), rgba(255, 180, 30), rgba(255, 215, 50), 0.38f);
            tri(0.0f, -8.2f,  7.8f, -6.8f,  6.8f, -9.4f, rgba(255, 235, 80), rgba(255, 180, 30), rgba(255, 215, 50), 0.38f);
            circ(0.0f, -8.2f, 1.1f, rgba(255, 60, 90), 0.39f);
            break;
        }
        case 9: { // Cyber Halo: clean hollow glowing golden-white elliptical ring (NO black hole!)
            drawLineRing(hx, hy - 5.2f * s, 7.2f * s, 2.4f * s, 24, 2.6f * s, rgba(255, 230, 90, 95), 0.36f);
            drawLineRing(hx, hy - 5.2f * s, 7.2f * s, 2.4f * s, 24, 1.25f * s, rgba(255, 248, 175, 245), 0.38f);
            // Subtle cyan cyber diamond nodes flanking the halo
            circ(-7.2f, -5.2f, 0.95f, rgba(0, 245, 255), 0.39f);
            circ( 7.2f, -5.2f, 0.95f, rgba(0, 245, 255), 0.39f);
            break;
        }
        case 10: { // Shogun Kabuto: crimson armored bowl, neck guards & sweeping golden kuwagata crest
            // Flanged neck guards (shikoro)
            quad(-7.8f,  0.4f, -4.6f, -1.6f, -4.2f,  1.8f, -8.4f,  2.2f,
                 rgba(155, 20, 35), rgba(185, 28, 45), rgba(120, 14, 26), rgba(130, 16, 28), 0.34f);
            quad( 4.6f, -1.6f,  7.8f,  0.4f,  8.4f,  2.2f,  4.2f,  1.8f,
                 rgba(185, 28, 45), rgba(155, 20, 35), rgba(130, 16, 28), rgba(120, 14, 26), 0.34f);
            // Crimson lacquer armored bowl
            circ(0.0f, -1.2f, 5.2f, rgba(175, 22, 38), 0.35f);
            rect(-5.4f, -1.2f, 10.8f, 2.2f, rgba(135, 16, 28), 0.36f);
            line(-5.4f,  1.0f,  5.4f,  1.0f, 0.85f, rgba(255, 210, 70), 0.37f);
            // Sweeping golden kuwagata V-crest
            tri(-0.4f, -2.0f, -8.0f, -8.6f, -3.2f, -4.8f, rgba(255, 215, 60), rgba(255, 245, 150), rgba(220, 165, 30), 0.38f);
            tri( 0.4f, -2.0f,  8.0f, -8.6f,  3.2f, -4.8f, rgba(255, 215, 60), rgba(255, 245, 150), rgba(220, 165, 30), 0.38f);
            // Glowing crimson crest gem
            circ(0.0f, -2.6f, 1.35f, rgba(255, 45, 80), 0.39f);
            circ(0.0f, -2.6f, 0.6f, rgba(255, 220, 220), 0.40f);
            break;
        }
        case 11: { // Astro Dome: hollow crystal glass bubble, visor glare arc, collar ring & comms antenna
            float dy = sy;
            // Side comms antenna
            C2D_DrawLine(sx + 9.2f * s, dy - 3.5f * s, rgba(210, 225, 240),
                         sx + 10.6f * s, dy - 11.2f * s, rgba(210, 225, 240), 0.9f * s, 0.34f);
            C2D_DrawCircleSolid(sx + 10.6f * s, dy - 11.6f * s, 0.35f, 1.15f * s, rgba(255, 100, 40));
            // Subtle glass dome fill + crisp hollow outer ring
            C2D_DrawCircleSolid(sx, dy, 0.34f, 10.6f * s, rgba(140, 235, 255, 38));
            drawLineRing(sx, dy, 10.6f * s, 10.6f * s, 24, 1.1f * s, rgba(190, 245, 255, 220), 0.37f);
            // Upper-left specular glass reflection arc
            for (int i = 0; i < 6; ++i) {
                float a0 = 3.5f + i * 0.22f;
                float a1 = 3.5f + (i + 1) * 0.22f;
                C2D_DrawLine(sx + std::cos(a0) * 8.2f * s, dy + std::sin(a0) * 8.2f * s, rgba(255, 255, 255, 190),
                             sx + std::cos(a1) * 8.2f * s, dy + std::sin(a1) * 8.2f * s, rgba(255, 255, 255, 190), 1.0f * s, 0.38f);
            }
            // Metallic collar ring below helmet
            C2D_DrawRectSolid(sx - 6.8f * s, dy + 8.0f * s, 0.36f, 13.6f * s, 2.2f * s, rgba(220, 230, 242));
            C2D_DrawRectSolid(sx - 6.8f * s, dy + 8.6f * s, 0.37f, 13.6f * s, 0.8f * s, rgba(255, 120, 40));
            break;
        }
        case 12: { // Abyssal Horns: sweeping curved obsidian-to-crimson horns w/ ember ridges & brow gem
            // Left sweeping horn
            tri(-5.4f,  0.4f, -9.2f, -5.0f, -2.0f, -0.4f, rgba(50, 12, 24), rgba(225, 30, 65), rgba(32, 8, 18), 0.35f);
            tri(-9.2f, -5.0f, -5.8f, -10.2f, -5.4f, -3.4f, rgba(225, 30, 65), rgba(255, 130, 90), rgba(145, 14, 38), 0.35f);
            line(-5.4f,  0.4f, -9.2f, -5.0f, 0.7f, rgba(255, 80, 100), 0.37f);
            line(-9.2f, -5.0f, -5.8f, -10.2f, 0.7f, rgba(255, 175, 120), 0.37f);
            // Right sweeping horn
            tri( 5.4f,  0.4f,  9.2f, -5.0f,  2.0f, -0.4f, rgba(50, 12, 24), rgba(225, 30, 65), rgba(32, 8, 18), 0.35f);
            tri( 9.2f, -5.0f,  5.8f, -10.2f,  5.4f, -3.4f, rgba(225, 30, 65), rgba(255, 130, 90), rgba(145, 14, 38), 0.35f);
            line( 5.4f,  0.4f,  9.2f, -5.0f, 0.7f, rgba(255, 80, 100), 0.37f);
            line( 9.2f, -5.0f,  5.8f, -10.2f, 0.7f, rgba(255, 175, 120), 0.37f);
            // Dark brow band + glowing ember gem
            rect(-5.6f, -0.6f, 11.2f, 1.8f, rgba(30, 12, 22), 0.37f);
            circ(0.0f, 0.2f, 1.2f, rgba(255, 50, 60), 0.38f);
            circ(0.0f, 0.2f, 0.55f, rgba(255, 220, 130), 0.39f);
            break;
        }
        case 13: { // Neon Crown: 5 shaded regal spires, outline, pearl tips & ruby/sapphire/emerald jewels
            // 5 spires
            tri(-6.4f, -0.8f, -7.2f, -5.8f, -3.6f, -0.8f, rgba(225, 170, 25), rgba(255, 235, 110), rgba(205, 150, 20), 0.35f);
            tri(-4.2f, -0.8f, -3.4f, -7.4f, -1.2f, -0.8f, rgba(245, 195, 45), rgba(255, 245, 140), rgba(215, 165, 25), 0.35f);
            tri(-2.4f, -0.8f,  0.0f, -9.0f,  2.4f, -0.8f, rgba(255, 215, 55), rgba(255, 250, 175), rgba(225, 175, 30), 0.35f);
            tri( 1.2f, -0.8f,  3.4f, -7.4f,  4.2f, -0.8f, rgba(215, 165, 25), rgba(255, 240, 125), rgba(195, 145, 20), 0.35f);
            tri( 3.6f, -0.8f,  7.2f, -5.8f,  6.4f, -0.8f, rgba(205, 150, 20), rgba(255, 225, 95), rgba(180, 130, 15), 0.35f);
            // Shaded base band
            quad(-6.6f, -1.2f,  6.6f, -1.2f,  6.2f,  1.2f, -6.2f,  1.2f,
                 rgba(255, 220, 70), rgba(210, 155, 20), rgba(180, 125, 15), rgba(235, 185, 35), 0.36f);
            line(-6.2f,  1.2f,  6.2f,  1.2f, 0.7f, rgba(145, 95, 10), 0.37f);
            // Pearl spire tips
            circ(-7.2f, -5.8f, 0.8f, rgba(255, 250, 235), 0.38f);
            circ(-3.4f, -7.4f, 0.9f, rgba(255, 250, 235), 0.38f);
            circ( 0.0f, -9.0f, 1.05f, rgba(255, 255, 240), 0.38f);
            circ( 3.4f, -7.4f, 0.9f, rgba(255, 250, 235), 0.38f);
            circ( 7.2f, -5.8f, 0.8f, rgba(255, 250, 235), 0.38f);
            // Jewels along band
            circ( 0.0f,  0.0f, 1.15f, rgba(255, 34, 85), 0.39f);
            circ(-3.4f,  0.0f, 0.85f, rgba(0, 245, 255), 0.39f);
            circ( 3.4f,  0.0f, 0.85f, rgba(0, 245, 255), 0.39f);
            break;
        }
        case 14: { // The Millionaire: gleaming gilded top hat, emerald cash band, $ emblem & diamond glint
            // Tall gilded crown
            quad(-5.5f, -10.2f,  5.5f, -10.2f,  4.6f, -0.6f, -4.6f, -0.6f,
                 rgba(255, 240, 130), rgba(220, 170, 25), rgba(190, 140, 18), rgba(255, 220, 80), 0.35f);
            // Gleaming vertical sheen
            quad(-4.0f, -9.8f, -1.6f, -9.8f, -1.4f, -3.0f, -3.4f, -3.0f,
                 rgba(255, 255, 220, 190), rgba(255, 245, 160, 40), rgba(255, 245, 160, 30), rgba(255, 255, 210, 160), 0.36f);
            // Emerald cash ribbon band + crisp gold $ medallion
            rect(-4.7f, -3.2f, 9.4f, 2.2f, rgba(0, 215, 120), 0.37f);
            circ(0.0f, -2.1f, 1.55f, rgba(255, 235, 95), 0.38f);
            line(0.0f, -3.1f, 0.0f, -1.1f, 0.55f, rgba(0, 140, 75), 0.39f);
            line(-0.6f, -2.6f, 0.6f, -2.6f, 0.5f, rgba(0, 140, 75), 0.39f);
            line(-0.6f, -1.6f, 0.6f, -1.6f, 0.5f, rgba(0, 140, 75), 0.39f);
            // Wide gilded brim
            rect(-8.2f, -0.9f, 16.4f, 2.2f, rgba(240, 190, 35), 0.36f);
            line(-8.2f, -0.9f,  8.2f, -0.9f, 0.75f, rgba(255, 250, 185), 0.38f);
            line(-8.2f,  1.3f,  8.2f,  1.3f, 0.75f, rgba(160, 110, 12), 0.38f);
            // Crown outlines
            line(-5.5f, -10.2f,  5.5f, -10.2f, 0.75f, rgba(255, 250, 195), 0.38f);
            line(-5.5f, -10.2f, -4.6f, -0.9f, 0.7f, rgba(255, 240, 160), 0.38f);
            line( 5.5f, -10.2f,  4.6f, -0.9f, 0.7f, rgba(165, 115, 15), 0.38f);
            // Diamond glint starburst on upper-right corner
            line( 5.4f, -11.4f,  5.4f, -7.8f, 0.65f, rgba(255, 255, 255), 0.39f);
            line( 3.6f,  -9.6f,  7.2f, -9.6f, 0.65f, rgba(255, 255, 255), 0.39f);
            circ( 5.4f,  -9.6f, 0.9f, rgba(0, 245, 255), 0.40f);
            break;
        }
        default: break;
    }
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

    // Cosmetic Hats (all 15 redesigned, shared between gameplay & Wardrobe preview!)
    drawHat(sx, sy, hatIdx, scale);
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

    // Title screen showcase (premium layered synthwave backdrop + animated hero ship)
    if (sim.state == STATE_TITLE) {
        const float cx = TOP_W * 0.5f;
        const float cy = TOP_H * 0.54f;
        const float t = static_cast<float>(sim.frames) * 0.03f;
        const float bob = std::sin(t * 2.0f) * 3.5f;
        const float hzY = 148.0f;

        // Deep layered night-sky & lower synthwave floor tint
        C2D_DrawRectSolid(0.0f, 0.0f, 0.06f, TOP_W, hzY, rgba(4, 8, 22, 235));
        C2D_DrawRectSolid(0.0f, hzY,  0.06f, TOP_W, TOP_H - hzY, rgba(16, 6, 30, 235));

        // Ambient radial horizon glow + synthwave sun disc behind ship
        C2D_DrawCircleSolid(cx, hzY - 12.0f, 0.08f, 68.0f, rgba(255, 34, 110, 24));
        C2D_DrawCircleSolid(cx, hzY - 12.0f, 0.09f, 44.0f, rgba(0, 220, 255, 22));
        C2D_DrawLine(0.0f, hzY, rgba(0, 245, 255, 40), cx, hzY, rgba(255, 50, 130, 190), 1.6f, 0.11f);
        C2D_DrawLine(cx, hzY, rgba(255, 50, 130, 190), TOP_W, hzY, rgba(0, 245, 255, 40), 1.6f, 0.11f);

        // Receding perspective floor grid
        for (int i = -6; i <= 6; ++i) {
            float botX = cx + i * 56.0f;
            float topX = cx + i * 11.0f;
            C2D_DrawLine(topX, hzY, rgba(0, 220, 255, 65),
                         botX, TOP_H, rgba(255, 34, 110, 95), 1.0f, 0.10f);
        }
        float scroll = std::fmod(t * 24.0f, 18.0f);
        for (int r = 0; r < 6; ++r) {
            float gy = hzY + 4.0f + r * r * 3.1f + scroll * (0.25f + r * 0.18f);
            if (gy > TOP_H) continue;
            uint8_t a = static_cast<uint8_t>(std::min(150.0f, 35.0f + r * 20.0f));
            C2D_DrawLine(0.0f, gy, rgba(0, 245, 255, a), TOP_W, gy, rgba(255, 40, 120, a), 1.0f, 0.10f);
        }

        // Drifting ambient neon motes
        for (int i = 0; i < 8; ++i) {
            float mx = std::fmod(i * 57.0f + 23.0f, TOP_W);
            float my = TOP_H - std::fmod(t * (12.0f + (i % 3) * 6.0f) + i * 33.0f, TOP_H);
            uint32_t mc = (i % 2 == 0) ? rgba(0, 245, 255, 95) : rgba(255, 60, 140, 90);
            C2D_DrawCircleSolid(mx, my, 0.11f, (i % 3 == 0) ? 2.0f : 1.3f, mc);
        }

        // Concentric hollow orbital rings around hero ship
        drawLineRing(cx, cy + bob, 48.0f, 22.0f, 28, 1.0f, rgba(0, 245, 255, 75), 0.16f);
        drawLineRing(cx, cy + bob, 62.0f, 28.0f, 32, 0.85f, rgba(255, 40, 110, 55), 0.15f);

        // Soft skin-matched radial aura + Hero Ship with bobbing & equipped skin/hat
        const ColorRGB skGlow = kSkins[sim.save.equippedSkin].glow;
        C2D_DrawCircleSolid(cx, cy + bob, 0.18f, 34.0f, rgb(skGlow, 42));
        drawShip(cx, cy + bob, -1.57f, sim.save.equippedSkin, sim.save.equippedHat, 2.15f);

        // 3 orbiting glowing spinning squares matching gameplay orbitals
        const ColorRGB orbCol = getEvoColor(sim.save.equippedSkin);
        for (int i = 0; i < 3; ++i) {
            float a = sim.player.orbitAngle + (kTwoPi / 3.0f) * i;
            float oxp = cx + std::cos(a) * 48.0f;
            float oyp = cy + bob + std::sin(a) * 22.0f;
            float sa = static_cast<float>(sim.frames) * 0.11f + i;
            float c0 = std::cos(sa) * 3.8f, s0 = std::sin(sa) * 3.8f;
            C2D_DrawCircleSolid(oxp, oyp, 0.24f, 6.2f, rgb(orbCol, 70));
            C2D_DrawTriangle(oxp + c0 - s0, oyp + s0 + c0, rgb(orbCol),
                             oxp - c0 - s0, oyp - s0 + c0, rgb(orbCol),
                             oxp - c0 + s0, oyp - s0 - c0, rgb(orbCol), 0.26f);
            C2D_DrawTriangle(oxp + c0 - s0, oyp + s0 + c0, rgb(orbCol),
                             oxp - c0 + s0, oyp - s0 - c0, rgb(orbCol),
                             oxp + c0 + s0, oyp + s0 - c0, rgb(orbCol), 0.26f);
        }

        // Crisp screen-corner framing brackets
        const float bk = 16.0f;
        const uint32_t bkCol = rgba(0, 245, 255, 165);
        C2D_DrawLine(8.0f, 8.0f, bkCol, 8.0f + bk, 8.0f, bkCol, 1.5f, 0.40f);
        C2D_DrawLine(8.0f, 8.0f, bkCol, 8.0f, 8.0f + bk, bkCol, 1.5f, 0.40f);
        C2D_DrawLine(TOP_W - 8.0f, 8.0f, bkCol, TOP_W - 8.0f - bk, 8.0f, bkCol, 1.5f, 0.40f);
        C2D_DrawLine(TOP_W - 8.0f, 8.0f, bkCol, TOP_W - 8.0f, 8.0f + bk, bkCol, 1.5f, 0.40f);
        C2D_DrawLine(8.0f, TOP_H - 8.0f, bkCol, 8.0f + bk, TOP_H - 8.0f, bkCol, 1.5f, 0.40f);
        C2D_DrawLine(8.0f, TOP_H - 8.0f, bkCol, 8.0f, TOP_H - 8.0f - bk, bkCol, 1.5f, 0.40f);
        C2D_DrawLine(TOP_W - 8.0f, TOP_H - 8.0f, bkCol, TOP_W - 8.0f - bk, TOP_H - 8.0f, bkCol, 1.5f, 0.40f);
        C2D_DrawLine(TOP_W - 8.0f, TOP_H - 8.0f, bkCol, TOP_W - 8.0f, TOP_H - 8.0f - bk, bkCol, 1.5f, 0.40f);

        // Layered glowing Title Logo + crisp subtitle
        C2D_DrawLine(74.0f, 44.0f, rgba(0, 245, 255, 0), 326.0f, 44.0f, rgba(0, 245, 255, 0), 1.0f, 0.41f);
        C2D_DrawLine(92.0f, 44.0f, rgba(0, 245, 255, 160), 308.0f, 44.0f, rgba(255, 34, 85, 160), 1.4f, 0.42f);
        drawText(cx + 1.5f, 20.5f, 0.80f, rgba(0, 120, 180, 190), "NEON SURVIVOR", true);
        drawText(cx - 1.0f, 18.0f, 0.80f, rgba(255, 34, 110, 120), "NEON SURVIVOR", true);
        drawText(cx,        19.0f, 0.80f, rgba(215, 252, 255),      "NEON SURVIVOR", true);
        drawText(cx + 1.0f, 48.0f, 0.46f, rgba(40, 0, 16, 220),     "LETHAL ORBIT  //  NEW 3DS", true);
        drawText(cx,        47.0f, 0.46f, rgba(255, 58, 112),       "LETHAL ORBIT  //  NEW 3DS", true);

        // Clean bottom control strip pill
        drawRectBorder(52.0f, 207.0f, 296.0f, 20.0f, 1.0f, rgba(6, 12, 26, 200), rgba(0, 245, 255, 95));
        drawText(cx, 211.0f, 0.36f, rgba(185, 232, 250), "L-STICK: MOVE   C-STICK: AIM   TAP BOTTOM TO PLAY", true);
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

    const float shipScale = sim.player.size / 7.5f;

    // Phalanx Shield indicator arc (INVERTED 180 deg on back side relative to Beam/aim!)
    if (sim.deflectorLevel > 0) {
        bool evo = (sim.uLevels[UPG_PHALANX] >= 10);
        ColorRGB pc = evo ? getEvoColor(sim.save.equippedSkin) : ColorRGB{0, 245, 255};
        float halfArc = 0.52f + std::min(0.65f, sim.deflectorLevel * 0.07f);
        float shieldAng = sim.player.aimAngle + 3.14159265f;
        float pr = 20.0f * shipScale;
        for (int k = -4; k <= 4; ++k) {
            float a = shieldAng + (k / 4.0f) * halfArc;
            C2D_DrawCircleSolid(sim.player.x + ox + std::cos(a) * pr,
                                sim.player.y + oy + std::sin(a) * pr,
                                0.26f, 2.4f * shipScale, rgb(pc, 230));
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
        // Left wing (scaled with Compact ship size)
        C2D_DrawTriangle(px - 6.0f * shipScale, py, wingCol,
                         px - 17.0f * shipScale, py + (-8.0f + flap) * shipScale, wingCol,
                         px - 14.0f * shipScale, py + (4.0f + flap * 0.5f) * shipScale, rgba(255, 255, 255, 110), 0.27f);
        // Right wing (scaled with Compact ship size)
        C2D_DrawTriangle(px + 6.0f * shipScale, py, wingCol,
                         px + 17.0f * shipScale, py + (-8.0f + flap) * shipScale, wingCol,
                         px + 14.0f * shipScale, py + (4.0f + flap * 0.5f) * shipScale, rgba(255, 255, 255, 110), 0.27f);
    }

    // Plating/Shield upgrade: secondary hollow hexagon outline around player (thin neon blue, no fill!)
    if (sim.uLevels[UPG_PLATING] > 0 || sim.deflectorLevel > 0) {
        float px = sim.player.x + ox, py = sim.player.y + oy;
        float sr = 16.0f * shipScale;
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

    // Player Ship (scaled noticeably by Compact upgrade!)
    if (sim.player.invulnTimer <= 0.0f || (sim.frames & 2) == 0) {
        drawShip(sim.player.x + ox, sim.player.y + oy, sim.player.aimAngle,
                 sim.save.equippedSkin, sim.save.equippedHat, shipScale);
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

    // Subtle gameplay corner framing ticks
    const uint32_t gbk = rgba(0, 245, 255, 110);
    C2D_DrawLine(4.0f, TOP_H - 4.0f, gbk, 18.0f, TOP_H - 4.0f, gbk, 1.2f, 0.38f);
    C2D_DrawLine(4.0f, TOP_H - 4.0f, gbk, 4.0f, TOP_H - 18.0f, gbk, 1.2f, 0.38f);
    C2D_DrawLine(TOP_W - 4.0f, TOP_H - 4.0f, gbk, TOP_W - 18.0f, TOP_H - 4.0f, gbk, 1.2f, 0.38f);
    C2D_DrawLine(TOP_W - 4.0f, TOP_H - 4.0f, gbk, TOP_W - 4.0f, TOP_H - 18.0f, gbk, 1.2f, 0.38f);

    // Polished Top HUD Bar (XP + beveled HP + LVL + Kills/Bits + Timer)
    C2D_DrawRectSolid(0, 0, 0.40f, TOP_W, 20.0f, rgba(5, 10, 24, 228));
    C2D_DrawRectSolid(0, 0, 0.405f, TOP_W, 5.0f, rgba(255, 255, 255, 14));
    float xpFrac = std::min(1.0f, static_cast<float>(sim.xp) / std::max<int32_t>(1, sim.nextXp));
    C2D_DrawRectSolid(0, 17.5f, 0.41f, TOP_W, 2.5f, rgba(16, 28, 48));
    C2D_DrawRectSolid(0, 17.5f, 0.42f, TOP_W * xpFrac, 2.5f, rgba(0, 245, 255));
    float hpFrac = std::max(0.0f, std::min(1.0f, sim.hp / std::max(1.0f, sim.maxHp)));
    uint32_t hpCol = hpFrac > 0.35f ? rgba(0, 255, 160) : rgba(255, 34, 85);
    drawRectBorder(6.0f, 4.0f, 94.0f, 9.0f, 0.9f, rgba(34, 10, 18), rgba(140, 200, 220, 140));
    C2D_DrawRectSolid(7.0f, 5.0f, 0.43f, 92.0f * hpFrac, 7.0f, hpCol);
    C2D_DrawRectSolid(7.0f, 5.0f, 0.44f, 92.0f * hpFrac, 2.5f, rgba(255, 255, 255, 65));

    char buf[96];
    std::snprintf(buf, sizeof(buf), "LVL %d", sim.level);
    drawText(106.0f, 2.5f, 0.38f, rgba(0, 245, 255), buf);
    std::snprintf(buf, sizeof(buf), "K:%" PRId32 "   BITS:%" PRId32, sim.runKills, sim.runBits);
    drawText(168.0f, 2.5f, 0.38f, rgba(255, 225, 95), buf);
    int secs = static_cast<int>(sim.runTimeSec);
    std::snprintf(buf, sizeof(buf), "%02d:%02d%s", secs / 60, secs % 60, sim.fastForward ? " 4X" : "");
    drawText(334.0f, 2.5f, 0.38f, sim.fastForward ? rgba(255, 215, 70) : rgba(220, 242, 255), buf, false);

    // Polished Boss HP Bar with outer glow & ability tags
    int bi = sim.getPrimaryBossIndex();
    if (bi >= 0) {
        const Enemy& boss = sim.enemies[bi];
        float bFrac = std::max(0.0f, std::min(1.0f, boss.hp / std::max(1.0f, boss.maxHp)));
        C2D_DrawRectSolid(48.0f, 22.0f, 0.41f, 304.0f, 14.0f, rgba(255, 34, 85, 36));
        drawRectBorder(50.0f, 24.0f, 300.0f, 10.0f, 1.2f, rgba(28, 5, 14, 235), rgba(255, 50, 100));
        C2D_DrawRectSolid(51.0f, 25.0f, 0.44f, 298.0f * bFrac, 8.0f, rgba(255, 34, 85));
        C2D_DrawRectSolid(51.0f, 25.0f, 0.45f, 298.0f * bFrac, 3.0f, rgba(255, 150, 175, 110));
        std::snprintf(buf, sizeof(buf), "DREADNOUGHT T%d [%s]", boss.bossTier, boss.bossAbilText);
        drawText(200.0f, 22.5f, 0.28f, rgba(255, 245, 245), buf, true);
    }

    // Achievement Toast
    if (sim.toastAchIdx >= 0 && sim.toastTimer > 0) {
        drawRectBorder(80.0f, 204.0f, 240.0f, 28.0f, 1.5f, rgba(10, 20, 38, 240), rgba(255, 215, 0));
        drawText(200.0f, 207.0f, 0.30f, rgba(255, 215, 0), "ACHIEVEMENT UNLOCKED!", true);
        drawText(200.0f, 218.0f, 0.34f, rgba(255, 255, 255), kAchievements[sim.toastAchIdx].name, true);
    }
}

void Renderer3DS::renderBottomTitle(const GameSim& sim) {
    auto drawMenuCard = [&](float x, float y, float w, float h, uint32_t fill, uint32_t accent,
                            bool selected, int frames, bool isPrimary = false) {
    // Soft outer glow halo when focused or primary PLAY button
    if (selected) {
        uint8_t ga = static_cast<uint8_t>(60 + 35 * std::sin(static_cast<float>(frames) * 0.16f));
        C2D_DrawRectSolid(x - 3.0f, y - 3.0f, 0.32f, w + 6.0f, h + 6.0f, rgba(255, 235, 120, ga));
    } else if (isPrimary) {
        C2D_DrawRectSolid(x - 2.0f, y - 2.0f, 0.32f, w + 4.0f, h + 4.0f, rgba(0, 245, 255, 42));
    }
    // Dark glass body + crisp border
    drawRectBorder(x, y, w, h, selected ? 2.0f : (isPrimary ? 1.8f : 1.2f), fill,
                   selected ? rgba(255, 235, 110) : accent);
    // Subtle top bevel glass sheen
    C2D_DrawRectSolid(x + 2.0f, y + 2.0f, 0.36f, w - 4.0f, isPrimary ? 9.0f : 6.0f,
                      rgba(255, 255, 255, isPrimary ? 24 : 14));
    // Left neon accent edge stripe
    C2D_DrawRectSolid(x + 2.0f, y + 4.0f, 0.37f, isPrimary ? 4.0f : 3.0f, h - 8.0f,
                      selected ? rgba(255, 235, 110) : accent);
    // Crisp focus corner brackets
    if (selected) {
        const float bk = 6.0f;
        const uint32_t fc = rgba(255, 245, 150);
        C2D_DrawLine(x - 2.0f, y - 2.0f, fc, x - 2.0f + bk, y - 2.0f, fc, 1.4f, 0.42f);
        C2D_DrawLine(x - 2.0f, y - 2.0f, fc, x - 2.0f, y - 2.0f + bk, fc, 1.4f, 0.42f);
        C2D_DrawLine(x + w + 2.0f, y + h + 2.0f, fc, x + w + 2.0f - bk, y + h + 2.0f, fc, 1.4f, 0.42f);
        C2D_DrawLine(x + w + 2.0f, y + h + 2.0f, fc, x + w + 2.0f, y + h + 2.0f - bk, fc, 1.4f, 0.42f);
    }
    };


    // Subtle outer console bevel & corner framing ticks
    drawRectBorder(5.0f, 4.0f, BOT_W - 10.0f, BOT_H - 8.0f, 1.0f, rgba(6, 11, 24, 150), rgba(0, 210, 255, 65));
    C2D_DrawLine(20.0f, 25.0f, rgba(0, 245, 255, 120), 300.0f, 25.0f, rgba(255, 34, 85, 110), 1.0f, 0.35f);

    // Layered header title
    drawText(161.0f, 9.0f, 0.54f, rgba(0, 100, 140, 200), "COMMAND CONSOLE", true);
    drawText(160.0f, 8.0f, 0.54f, rgba(0, 245, 255), "COMMAND CONSOLE", true);

    // Status pill showing Bits, Best time & Active Save Slot
    drawRectBorder(24.0f, 28.0f, 272.0f, 16.0f, 1.0f, rgba(10, 18, 34, 220), rgba(255, 215, 80, 95));
    char buf[64];
    std::snprintf(buf, sizeof(buf), "BITS: %" PRId32 "   BEST: %" PRId32 "s   S%d",
                  sim.save.bits, sim.save.statsMaxSurvive, sim.activeSlot + 1);
    drawText(160.0f, 30.0f, 0.36f, rgba(255, 225, 95), buf, true);

    // Arena mode switcher (cursor 0) — exact same hitbox/coords
    drawMenuCard(24.0f, 48.0f, 272.0f, 26.0f, rgba(12, 22, 42, 235), rgba(0, 245, 255), sim.menuCursor == 0, sim.frames);
    std::snprintf(buf, sizeof(buf), "<  MODE: %s  >", kModeNames[sim.mode]);
    drawText(160.0f, 54.0f, 0.42f, rgba(235, 250, 255), buf, true);

    // Play Button (cursor 1) — elevated hero CTA with exact same hitbox/coords
    drawMenuCard(24.0f, 82.0f, 272.0f, 38.0f, rgba(0, 88, 118, 245), rgba(0, 250, 255), sim.menuCursor == 1, sim.frames, true);
    drawRectBorder(27.0f, 85.0f, 266.0f, 32.0f, 0.8f, rgba(0, 0, 0, 0), rgba(140, 255, 255, 95));
    drawText(161.0f, 93.0f, 0.58f, rgba(0, 30, 46, 220), "INITIALIZE DRIVE  [A]", true);
    drawText(160.0f, 92.0f, 0.58f, rgba(255, 255, 255), "INITIALIZE DRIVE  [A]", true);

    // 2x2 Menu Grid (cursors 2..5) — exact same hitboxes/coords
    drawMenuCard(18.0f, 128.0f, 136.0f, 34.0f, rgba(22, 18, 44, 235), rgba(180, 120, 255), sim.menuCursor == 2, sim.frames);
    drawText(86.0f, 139.0f, 0.42f, rgba(238, 224, 255), "WARDROBE", true);
    drawMenuCard(166.0f, 128.0f, 136.0f, 34.0f, rgba(28, 24, 18, 235), rgba(255, 215, 0), sim.menuCursor == 3, sim.frames);
    drawText(234.0f, 139.0f, 0.42f, rgba(255, 242, 185), "RECORDS", true);
    drawMenuCard(18.0f, 168.0f, 136.0f, 34.0f, rgba(12, 24, 42, 235), rgba(0, 220, 255), sim.menuCursor == 4, sim.frames);
    drawText(86.0f, 179.0f, 0.42f, rgba(195, 246, 255), "ARCHIVE", true);
    drawMenuCard(166.0f, 168.0f, 136.0f, 34.0f, rgba(34, 14, 26, 235), rgba(255, 60, 100), sim.menuCursor == 5, sim.frames);
    drawText(234.0f, 179.0f, 0.42f, rgba(255, 198, 212), "BESTIARY", true);

    // Bottom utility strip (cursors 6..7) — exact same hitboxes/coords
    uint32_t autoAcc = sim.autoStack ? rgba(0, 255, 160) : rgba(0, 210, 255);
    drawMenuCard(18.0f, 208.0f, 136.0f, 26.0f, rgba(10, 18, 30, 235), autoAcc, sim.menuCursor == 6, sim.frames);
    drawText(86.0f, 214.0f, 0.34f, sim.autoStack ? rgba(190, 255, 225) : rgba(200, 240, 255),
             sim.autoStack ? "AUTO-STACK: ON" : "AUTO-STACK: OFF", true);
    drawMenuCard(166.0f, 208.0f, 136.0f, 26.0f, rgba(16, 26, 46, 235), rgba(0, 245, 255), sim.menuCursor == 7, sim.frames);
    drawText(234.0f, 214.0f, 0.34f, rgba(185, 242, 255), "SAVES", true);
}

void Renderer3DS::renderBottomHud(const GameSim& sim) {
    auto glassCard = [&](float x, float y, float w, float h, uint32_t fill, uint32_t accent) {
        drawRectBorder(x, y, w, h, 1.1f, fill, accent);
        C2D_DrawRectSolid(x + 2.0f, y + 2.0f, 0.35f, w - 4.0f, 5.0f, rgba(255, 255, 255, 14));
        C2D_DrawRectSolid(x + 2.0f, y + 4.0f, 0.36f, 3.0f, h - 8.0f, accent);
    };
    drawRectBorder(5.0f, 4.0f, BOT_W - 10.0f, BOT_H - 8.0f, 1.0f, rgba(6, 11, 24, 150), rgba(0, 210, 255, 65));
    C2D_DrawLine(20.0f, 25.0f, rgba(0, 245, 255, 120), 300.0f, 25.0f, rgba(255, 34, 85, 110), 1.0f, 0.35f);
    drawText(161.0f, 8.0f, 0.48f, rgba(0, 90, 130, 190), "TACTICAL READOUT", true);
    drawText(160.0f, 7.0f, 0.48f, rgba(0, 245, 255), "TACTICAL READOUT", true);

    glassCard(14.0f, 30.0f, 292.0f, 58.0f, rgba(10, 18, 36, 230), rgba(0, 220, 255));
    char buf[64];
    std::snprintf(buf, sizeof(buf), "HP: %.0f / %.0f   LVL: %d", sim.hp, sim.maxHp, sim.level);
    drawText(24.0f, 35.0f, 0.40f, rgba(235, 248, 255), buf);
    std::snprintf(buf, sizeof(buf), "KILLS: %" PRId32 "   BOSSES: %" PRId32, sim.runKills, sim.bossesDefeated);
    drawText(24.0f, 53.0f, 0.40f, rgba(255, 225, 95), buf);
    std::snprintf(buf, sizeof(buf), "MODE: %s   %s", kModeNames[sim.mode], sim.autoStack ? "[AUTO]" : "");
    drawText(24.0f, 70.0f, 0.34f, rgba(140, 225, 255), buf);

    auto drawCdBar = [&](float y, const char* label, bool unlocked, int cd, int maxCd, uint32_t col) {
        drawRectBorder(14.0f, y, 292.0f, 22.0f, 1.1f, rgba(10, 16, 30, 235), unlocked ? col : rgba(70, 75, 95));
        if (unlocked && maxCd > 0) {
            float ready = 1.0f - (static_cast<float>(cd) / static_cast<float>(maxCd));
            C2D_DrawRectSolid(15.0f, y + 1.0f, 0.05f, 290.0f * ready, 20.0f, rgba(0, 140, 175, 115));
            C2D_DrawRectSolid(15.0f, y + 1.0f, 0.06f, 290.0f * ready, 5.0f, rgba(255, 255, 255, 20));
        }
        drawText(22.0f, y + 4.0f, 0.36f, unlocked ? rgba(255, 255, 255) : rgba(120, 130, 150),
                 unlocked ? (cd == 0 ? label : "RECHARGING...") : "LOCKED (BUY IN META SHOP)");
    };
    drawCdBar(96.0f,  "VOID DASH  [R / Y]  READY", sim.save.unlockedDash != 0, sim.dashCd, 180, rgba(0, 245, 255));
    drawCdBar(124.0f, "CHRONO SLOW  [L / X]  READY", sim.save.unlockedSlow != 0, sim.slowCd, 900, rgba(180, 80, 255));
    drawCdBar(152.0f, "FEEDBACK NOVA  [ZR]  READY", sim.save.unlockedEmp != 0, sim.empCd, 1500, rgba(255, 215, 0));

    glassCard(14.0f, 184.0f, 292.0f, 46.0f, rgba(8, 12, 24, 225), rgba(0, 160, 200));
    drawText(160.0f, 190.0f, 0.32f, rgba(185, 235, 252), "L-STICK / D-PAD: MOVE   C-STICK: AIM", true);
    drawText(160.0f, 204.0f, 0.32f, rgba(185, 235, 252), "ZL: 4X SPEED   SELECT: AUTO-STACK   START: PAUSE", true);
    drawText(160.0f, 217.0f, 0.30f, rgba(255, 195, 85), "A: TELEPORT (WHEN THRUSTERS LVL 10+)", true);
}

void Renderer3DS::renderBottomLevelUp(const GameSim& sim) {
    auto panel = [&](float x, float y, float w, float h, uint32_t fill, uint32_t accent, bool sel) {
        if (sel) {
            uint8_t ga = static_cast<uint8_t>(60 + 35 * std::sin(static_cast<float>(sim.frames) * 0.16f));
            C2D_DrawRectSolid(x - 3.0f, y - 3.0f, 0.32f, w + 6.0f, h + 6.0f, rgba(255, 235, 120, ga));
        }
        drawRectBorder(x, y, w, h, sel ? 2.0f : 1.2f, fill, sel ? rgba(255, 235, 110) : accent);
        C2D_DrawRectSolid(x + 2.0f, y + 2.0f, 0.36f, w - 4.0f, 7.0f, rgba(255, 255, 255, 16));
        C2D_DrawRectSolid(x + 2.0f, y + 4.0f, 0.37f, 4.0f, h - 8.0f, sel ? rgba(255, 235, 110) : accent);
    };
    drawRectBorder(5.0f, 4.0f, BOT_W - 10.0f, BOT_H - 8.0f, 1.0f, rgba(6, 11, 24, 155), rgba(0, 210, 255, 70));
    C2D_DrawLine(20.0f, 29.0f, rgba(0, 245, 255, 130), 300.0f, 29.0f, rgba(255, 215, 0, 110), 1.0f, 0.35f);
    drawText(161.0f, 9.0f, 0.54f, rgba(0, 100, 140, 200), "SYSTEM UPGRADE", true);
    drawText(160.0f, 8.0f, 0.54f, rgba(0, 245, 255), "SYSTEM UPGRADE", true);

    for (int i = 0; i < 3; ++i) {
        int id = sim.levelUpChoices[i];
        int curLvl = sim.uLevels[id];
        bool sel = (sim.levelUpCursor == i);
        bool isEvo = (curLvl == 9 && kUpgrades[id].hasEvo);
        float y = 38.0f + i * 64.0f;
        uint32_t border = isEvo ? rgb(getEvoColor(sim.save.equippedSkin))
                        : (sel ? rgba(0, 245, 255) : rgba(70, 110, 155));
        panel(14.0f, y, 292.0f, 56.0f, isEvo ? rgba(36, 20, 18, 240) : rgba(12, 22, 42, 238), border, sel);
        char title[64];
        std::snprintf(title, sizeof(title), "%s  (LVL %d -> %d)", kUpgrades[id].shortName, curLvl, curLvl + 1);
        drawText(26.0f, y + 8.0f, 0.44f, isEvo ? rgb(getEvoColor(sim.save.equippedSkin)) : rgba(0, 245, 255), title);
        drawText(26.0f, y + 29.0f, 0.34f, rgba(225, 240, 255),
                 isEvo ? kUpgrades[id].evoDesc : kUpgrades[id].desc);
    }
}

void Renderer3DS::renderBottomPaused(const GameSim& sim) {
    auto btn = [&](float x, float y, float w, float h, uint32_t fill, uint32_t acc, bool sel) {
        if (sel) {
            uint8_t ga = static_cast<uint8_t>(60 + 35 * std::sin(static_cast<float>(sim.frames) * 0.16f));
            C2D_DrawRectSolid(x - 3.0f, y - 3.0f, 0.32f, w + 6.0f, h + 6.0f, rgba(255, 235, 120, ga));
        }
        drawRectBorder(x, y, w, h, sel ? 2.0f : 1.4f, fill, sel ? rgba(255, 235, 110) : acc);
        C2D_DrawRectSolid(x + 2.0f, y + 2.0f, 0.36f, w - 4.0f, 7.0f, rgba(255, 255, 255, 18));
        C2D_DrawRectSolid(x + 2.0f, y + 4.0f, 0.37f, 4.0f, h - 8.0f, sel ? rgba(255, 235, 110) : acc);
    };
    drawRectBorder(5.0f, 4.0f, BOT_W - 10.0f, BOT_H - 8.0f, 1.0f, rgba(6, 11, 24, 175), rgba(0, 210, 255, 80));
    C2D_DrawLine(28.0f, 46.0f, rgba(0, 245, 255, 140), 292.0f, 46.0f, rgba(255, 34, 85, 120), 1.0f, 0.35f);
    drawText(161.0f, 19.0f, 0.62f, rgba(0, 90, 130, 200), "PAUSED", true);
    drawText(160.0f, 18.0f, 0.62f, rgba(0, 245, 255), "PAUSED", true);

    btn(36.0f, 60.0f,  248.0f, 42.0f, rgba(0, 68, 92, 240),  rgba(0, 245, 255), sim.pauseCursor == 0);
    drawText(160.0f, 73.0f, 0.50f, rgba(255, 255, 255), "RESUME  [START]", true);
    btn(36.0f, 112.0f, 248.0f, 42.0f, rgba(20, 26, 44, 238), rgba(255, 215, 0), sim.pauseCursor == 1);
    drawText(160.0f, 125.0f, 0.44f, rgba(255, 238, 185), sim.autoStack ? "AUTO-STACK: ON" : "AUTO-STACK: OFF", true);
    btn(36.0f, 164.0f, 248.0f, 42.0f, rgba(44, 12, 22, 240), rgba(255, 34, 85), sim.pauseCursor == 2);
    drawText(160.0f, 177.0f, 0.46f, rgba(255, 205, 215), "END RUN / SHOP", true);
}

void Renderer3DS::renderBottomGameOver(const GameSim& sim) {
    drawRectBorder(5.0f, 4.0f, BOT_W - 10.0f, BOT_H - 8.0f, 1.0f, rgba(10, 8, 22, 175), rgba(255, 40, 90, 90));
    C2D_DrawLine(18.0f, 24.0f, rgba(255, 34, 85, 160), 302.0f, 24.0f, rgba(255, 215, 0, 110), 1.0f, 0.35f);
    drawText(161.0f, 6.0f, 0.54f, rgba(60, 0, 20, 210), "HULL BREACHED", true);
    drawText(160.0f, 5.0f, 0.54f, rgba(255, 42, 92), "HULL BREACHED", true);

    drawRectBorder(8.0f, 27.0f, 304.0f, 16.0f, 1.0f, rgba(12, 18, 34, 225), rgba(255, 215, 80, 100));
    char buf[64];
    std::snprintf(buf, sizeof(buf), "BITS: %" PRId32 "   RUN: +%" PRId32 "   KILLS: %" PRId32, sim.save.bits, sim.runBits, sim.runKills);
    drawText(160.0f, 29.0f, 0.35f, rgba(255, 225, 95), buf, true);

    auto btn = [&](int id, float x, float y, float w, const char* lbl, int32_t cost, uint32_t col) {
        bool sel = (sim.shopCursor == id);
        if (sel) {
            uint8_t ga = static_cast<uint8_t>(55 + 35 * std::sin(static_cast<float>(sim.frames) * 0.16f));
            C2D_DrawRectSolid(x - 2.0f, y - 2.0f, 0.32f, w + 4.0f, 38.0f, rgba(255, 235, 120, ga));
        }
        drawRectBorder(x, y, w, 34.0f, sel ? 1.8f : 1.1f, rgba(14, 20, 38, 238), sel ? rgba(255, 235, 110) : col);
        C2D_DrawRectSolid(x + 2.0f, y + 2.0f, 0.36f, w - 4.0f, 5.0f, rgba(255, 255, 255, 15));
        C2D_DrawRectSolid(x + 2.0f, y + 4.0f, 0.37f, 2.5f, 26.0f, sel ? rgba(255, 235, 110) : col);
        drawText(x + w * 0.5f, y + 4.0f, 0.32f, rgba(255, 255, 255), lbl, true);
        char cb[32];
        std::snprintf(cb, sizeof(cb), "%" PRId32 " B", cost);
        drawText(x + w * 0.5f, y + 18.0f, 0.30f, sim.save.bits >= cost ? rgba(0, 255, 160) : rgba(255, 90, 115), cb, true);
    };
    btn(0, 8.0f,   48.0f, 98.0f, "HULL+", getMetaCost(sim.save.hpLvl, 10),   rgba(0, 245, 255));
    btn(1, 111.0f, 48.0f, 98.0f, "SPD+",  getMetaCost(sim.save.spdLvl, 10),  rgba(0, 245, 255));
    btn(2, 214.0f, 48.0f, 98.0f, "RATE+", getMetaCost(sim.save.rateLvl, 10), rgba(0, 245, 255));
    btn(3, 8.0f,   88.0f, 148.0f, "BIT MULT+", getMetaCost(sim.save.bitLvl, 30), rgba(255, 190, 40));
    btn(4, 164.0f, 88.0f, 148.0f, "MAGNET+",   getMetaCost(sim.save.magLvl, 25), rgba(180, 80, 255));

    btn(5, 8.0f,   130.0f, 98.0f, sim.save.unlockedDash ? "DASH OK" : "DASH", 1000, rgba(0, 245, 255));
    btn(6, 111.0f, 130.0f, 98.0f, sim.save.unlockedSlow ? "SLOW OK" : "SLOW", 250000, rgba(180, 80, 255));
    btn(7, 214.0f, 130.0f, 98.0f, sim.save.unlockedEmp  ? "NOVA OK" : "NOVA", 500000, rgba(255, 215, 0));

    auto actBtn = [&](int id, float x, float w, uint32_t fill, uint32_t acc, const char* lbl, uint32_t tcol) {
        bool sel = (sim.shopCursor == id);
        if (sel) {
            uint8_t ga = static_cast<uint8_t>(60 + 35 * std::sin(static_cast<float>(sim.frames) * 0.16f));
            C2D_DrawRectSolid(x - 2.0f, 176.0f, 0.32f, w + 4.0f, 48.0f, rgba(255, 235, 120, ga));
        }
        drawRectBorder(x, 178.0f, w, 44.0f, sel ? 2.0f : 1.5f, fill, sel ? rgba(255, 235, 110) : acc);
        C2D_DrawRectSolid(x + 2.0f, 180.0f, 0.36f, w - 4.0f, 8.0f, rgba(255, 255, 255, 20));
        drawText(x + w * 0.5f, 192.0f, 0.46f, tcol, lbl, true);
    };
    actBtn(8, 8.0f,   148.0f, rgba(0, 88, 118, 245),  rgba(0, 245, 255),   "RETRY [START]", rgba(255, 255, 255));
    actBtn(9, 164.0f, 148.0f, rgba(20, 24, 44, 240),  rgba(180, 200, 230), "TITLE  [B]",    rgba(225, 238, 255));
}

void Renderer3DS::renderBottomWardrobe(const GameSim& sim) {
    drawRectBorder(5.0f, 4.0f, BOT_W - 10.0f, BOT_H - 8.0f, 1.0f, rgba(6, 11, 24, 155), rgba(180, 80, 255, 75));
    drawRectBorder(8.0f, 6.0f, 94.0f, 26.0f, 1.4f, sim.wardrobeTab == 0 ? rgba(0, 86, 118) : rgba(14, 20, 36), rgba(0, 245, 255));
    drawText(55.0f, 12.0f, 0.38f, rgba(255,255,255), "SKINS", true);
    drawRectBorder(108.0f, 6.0f, 94.0f, 26.0f, 1.4f, sim.wardrobeTab == 1 ? rgba(92, 32, 128) : rgba(14, 20, 36), rgba(180, 80, 255));
    drawText(155.0f, 12.0f, 0.38f, rgba(255,255,255), "HATS", true);
    drawRectBorder(218.0f, 6.0f, 94.0f, 26.0f, 1.2f, rgba(40, 14, 24), rgba(255, 60, 100));
    drawText(265.0f, 12.0f, 0.38f, rgba(255,255,255), "BACK [B]", true);
    C2D_DrawLine(12.0f, 36.0f, rgba(0, 245, 255, 95), 308.0f, 36.0f, rgba(180, 80, 255, 95), 1.0f, 0.35f);

    int total = (sim.wardrobeTab == 0) ? NUM_SKINS : NUM_HATS;
    for (int i = 0; i < 5; ++i) {
        int idx = sim.wardrobeScroll + i;
        if (idx >= total) break;
        float y = 42.0f + i * 36.0f;
        bool owned = (sim.wardrobeTab == 0) ? ((sim.save.unlockedSkinsMask & (1u << idx)) != 0)
                                            : ((sim.save.unlockedHatsMask & (1u << idx)) != 0);
        bool eq = (sim.wardrobeTab == 0) ? (sim.save.equippedSkin == idx) : (sim.save.equippedHat == idx);
        bool sel = (sim.wardrobeCursor == idx);
        uint32_t acc = eq ? rgba(0, 255, 160) : (owned ? rgba(0, 220, 255) : rgba(85, 110, 150));
        if (sel) {
            uint8_t ga = static_cast<uint8_t>(55 + 35 * std::sin(static_cast<float>(sim.frames) * 0.16f));
            C2D_DrawRectSolid(10.0f, y - 2.0f, 0.32f, 300.0f, 36.0f, rgba(255, 235, 120, ga));
        }
        drawRectBorder(12.0f, y, 296.0f, 32.0f, sel ? 1.8f : 1.1f, rgba(12, 20, 38, 238), sel ? rgba(255, 235, 110) : acc);
        C2D_DrawRectSolid(14.0f, y + 2.0f, 0.36f, 292.0f, 5.0f, rgba(255, 255, 255, 14));
        C2D_DrawRectSolid(14.0f, y + 4.0f, 0.37f, 3.0f, 24.0f, sel ? rgba(255, 235, 110) : acc);

        const char* name = (sim.wardrobeTab == 0) ? kSkins[idx].name : kHats[idx].name;
        int32_t cost = (sim.wardrobeTab == 0) ? kSkins[idx].cost : kHats[idx].cost;
        drawText(24.0f, y + 9.0f, 0.40f, rgba(255, 255, 255), name);
        char status[32];
        if (eq) std::snprintf(status, sizeof(status), "EQUIPPED");
        else if (owned) std::snprintf(status, sizeof(status), "EQUIP");
        else std::snprintf(status, sizeof(status), "%" PRId32 " B", cost);
        drawText(220.0f, y + 9.0f, 0.36f, eq ? rgba(0, 255, 160) : (owned ? rgba(0, 245, 255) : rgba(255, 215, 80)), status);
    }
    drawText(160.0f, 224.0f, 0.30f, rgba(170, 215, 238), "D-PAD UP/DN: SCROLL   L/R: TAB   TAP: EQUIP/BUY", true);
}

void Renderer3DS::renderBottomAchievements(const GameSim& sim) {
    drawRectBorder(5.0f, 4.0f, BOT_W - 10.0f, BOT_H - 8.0f, 1.0f, rgba(6, 11, 24, 155), rgba(255, 215, 0, 75));
    drawRectBorder(220.0f, 6.0f, 92.0f, 24.0f, 1.1f, rgba(40, 14, 24), rgba(255, 60, 100));
    drawText(266.0f, 11.0f, 0.34f, rgba(255, 255, 255), "BACK [B]", true);
    drawText(13.0f, 10.0f, 0.45f, rgba(120, 90, 0, 190), "SERVICE RECORDS");
    drawText(12.0f, 9.0f, 0.45f, rgba(255, 215, 0), "SERVICE RECORDS");
    C2D_DrawLine(12.0f, 34.0f, rgba(255, 215, 0, 120), 308.0f, 34.0f, rgba(0, 245, 255, 85), 1.0f, 0.35f);
    for (int i = 0; i < 5; ++i) {
        int idx = sim.achScroll + i;
        if (idx >= NUM_ACHIEVEMENTS) break;
        bool done = (sim.save.achMask & (1u << idx)) != 0;
        float y = 40.0f + i * 38.0f;
        uint32_t acc = done ? rgba(0, 255, 160) : rgba(85, 100, 130);
        drawRectBorder(12.0f, y, 296.0f, 34.0f, 1.1f, done ? rgba(10, 28, 28, 238) : rgba(12, 20, 36, 235), acc);
        C2D_DrawRectSolid(14.0f, y + 2.0f, 0.36f, 292.0f, 5.0f, rgba(255, 255, 255, 13));
        C2D_DrawRectSolid(14.0f, y + 4.0f, 0.37f, 3.0f, 26.0f, acc);
        drawText(22.0f, y + 3.0f, 0.36f, done ? rgba(0, 255, 160) : rgba(255, 255, 255), kAchievements[idx].name);
        drawText(22.0f, y + 18.0f, 0.30f, rgba(185, 215, 240), kAchievements[idx].desc);
    }
}

void Renderer3DS::renderBottomArchive(const GameSim& sim) {
    drawRectBorder(5.0f, 4.0f, BOT_W - 10.0f, BOT_H - 8.0f, 1.0f, rgba(6, 11, 24, 155), rgba(0, 220, 255, 75));
    drawRectBorder(220.0f, 6.0f, 92.0f, 24.0f, 1.1f, rgba(40, 14, 24), rgba(255, 60, 100));
    drawText(266.0f, 11.0f, 0.34f, rgba(255, 255, 255), "BACK [B]", true);
    drawText(13.0f, 10.0f, 0.45f, rgba(0, 90, 130, 190), "ABILITY ARCHIVE");
    drawText(12.0f, 9.0f, 0.45f, rgba(0, 245, 255), "ABILITY ARCHIVE");
    C2D_DrawLine(12.0f, 34.0f, rgba(0, 245, 255, 120), 308.0f, 34.0f, rgba(180, 80, 255, 95), 1.0f, 0.35f);

    const UpgradeDef& u = kUpgrades[sim.archiveCursor];
    char hdr[64];
    std::snprintf(hdr, sizeof(hdr), "[%d/%d] %s", sim.archiveCursor + 1, NUM_UPGRADES, u.fullName);
    drawRectBorder(14.0f, 44.0f, 292.0f, 150.0f, 1.5f, rgba(12, 22, 42, 240), rgba(0, 245, 255));
    C2D_DrawRectSolid(16.0f, 46.0f, 0.36f, 288.0f, 10.0f, rgba(255, 255, 255, 16));
    C2D_DrawRectSolid(16.0f, 48.0f, 0.37f, 4.0f, 142.0f, rgba(0, 245, 255));
    drawText(26.0f, 58.0f, 0.44f, rgba(0, 245, 255), hdr);
    int reqBoss = GameSim::getUpgradeUnlockBoss(sim.archiveCursor);
    char unlockBuf[64];
    if (reqBoss == 0) std::snprintf(unlockBuf, sizeof(unlockBuf), "STATUS: AVAILABLE FROM LVL 1");
    else std::snprintf(unlockBuf, sizeof(unlockBuf), "UNLOCKS AFTER BOSS #%d", reqBoss);
    drawText(26.0f, 78.0f, 0.33f, reqBoss == 0 ? rgba(0, 255, 160) : rgba(255, 195, 65), unlockBuf);
    drawText(26.0f, 98.0f, 0.38f, rgba(235, 245, 255), u.desc);
    C2D_DrawLine(26.0f, 120.0f, rgba(255, 200, 60, 110), 292.0f, 120.0f, rgba(0, 245, 255, 50), 1.0f, 0.36f);
    drawText(26.0f, 128.0f, 0.36f, rgba(255, 205, 70), u.hasEvo ? "LVL 10 EVOLUTION:" : "NO EVOLUTION");
    if (u.hasEvo) drawText(26.0f, 148.0f, 0.36f, rgba(255, 238, 190), u.evoDesc);
    drawText(160.0f, 212.0f, 0.32f, rgba(170, 215, 238), "D-PAD UP / DOWN TO BROWSE", true);
}

void Renderer3DS::renderBottomBestiary(const GameSim& sim) {
    drawRectBorder(5.0f, 4.0f, BOT_W - 10.0f, BOT_H - 8.0f, 1.0f, rgba(8, 8, 22, 155), rgba(255, 60, 100, 80));
    drawRectBorder(220.0f, 6.0f, 92.0f, 24.0f, 1.1f, rgba(40, 14, 24), rgba(255, 60, 100));
    drawText(266.0f, 11.0f, 0.34f, rgba(255, 255, 255), "BACK [B]", true);
    drawText(13.0f, 10.0f, 0.45f, rgba(90, 10, 30, 190), "THREAT DATABASE");
    drawText(12.0f, 9.0f, 0.45f, rgba(255, 60, 100), "THREAT DATABASE");
    C2D_DrawLine(12.0f, 34.0f, rgba(255, 60, 100, 120), 308.0f, 34.0f, rgba(180, 80, 255, 85), 1.0f, 0.35f);

    int idx = sim.bestiaryCursor;
    if (idx < 0 || idx >= NUM_BESTIARY) idx = 0;
    uint32_t kills = sim.save.enemyKills[idx];
    bool unlocked = (kills > 0);
    if (!unlocked) {
        drawRectBorder(14.0f, 44.0f, 292.0f, 150.0f, 1.5f, rgba(18, 12, 24, 240), rgba(110, 60, 85));
        C2D_DrawRectSolid(16.0f, 46.0f, 0.36f, 288.0f, 10.0f, rgba(255, 255, 255, 10));
        C2D_DrawRectSolid(16.0f, 48.0f, 0.37f, 4.0f, 142.0f, rgba(120, 65, 90));
        C2D_DrawCircleSolid(266.0f, 88.0f, 0.22f, 18.0f, rgba(28, 20, 34));
        drawText(266.0f, 77.0f, 0.65f, rgba(160, 100, 130), "?", true);
        char hdr[48];
        std::snprintf(hdr, sizeof(hdr), "[%d/%d] ???", idx + 1, NUM_BESTIARY);
        drawText(26.0f, 58.0f, 0.48f, rgba(190, 130, 155), hdr);
        drawText(26.0f, 92.0f, 0.36f, rgba(255, 140, 160), "LOCKED - DEFEAT TO UNLOCK");
        drawText(26.0f, 126.0f, 0.34f, rgba(175, 160, 190), "Destroy at least 1 on this save slot.");
        drawText(160.0f, 212.0f, 0.32f, rgba(170, 215, 238), "D-PAD UP / DOWN TO BROWSE", true);
        return;
    }
    const BestiaryDef& b = kBestiary[idx];
    drawRectBorder(14.0f, 44.0f, 292.0f, 150.0f, 1.5f, rgba(22, 12, 26, 240), rgb(b.color));
    C2D_DrawRectSolid(16.0f, 46.0f, 0.36f, 288.0f, 10.0f, rgba(255, 255, 255, 15));
    C2D_DrawRectSolid(16.0f, 48.0f, 0.37f, 4.0f, 142.0f, rgb(b.color));
    drawEnemyVisual(266.0f, 88.0f, idx, 16.0f, -1.57f, static_cast<float>(sim.frames) * 0.04f, false, idx == ENEMY_AEGIS, idx == ENEMY_DREADNOUGHT ? 3 : 0, idx == ENEMY_DREADNOUGHT ? 2 : 0);
    drawText(26.0f, 58.0f, 0.48f, rgb(b.color), b.name);
    char stats[64];
    std::snprintf(stats, sizeof(stats), "HP: %s   SPD: %s   AI: %s", b.hpLabel, b.spdLabel, b.behLabel);
    drawText(26.0f, 88.0f, 0.34f, rgba(255, 225, 165), stats);
    char kbuf[48];
    std::snprintf(kbuf, sizeof(kbuf), "DEFEATED: %" PRIu32, kills);
    drawText(26.0f, 108.0f, 0.33f, rgba(0, 255, 160), kbuf);
    C2D_DrawLine(26.0f, 125.0f, rgb(b.color, 110), 292.0f, 125.0f, rgba(255, 255, 255, 30), 1.0f, 0.36f);
    drawText(26.0f, 134.0f, 0.36f, rgba(235, 240, 255), b.desc);
    drawText(160.0f, 212.0f, 0.32f, rgba(170, 215, 238), "D-PAD UP / DOWN TO BROWSE", true);
}

void Renderer3DS::renderBottomSaves(const GameSim& sim) {
    drawRectBorder(5.0f, 4.0f, BOT_W - 10.0f, BOT_H - 8.0f, 1.0f, rgba(6, 11, 24, 155), rgba(0, 220, 255, 75));
    drawRectBorder(220.0f, 6.0f, 92.0f, 24.0f, 1.1f, rgba(40, 14, 24), rgba(255, 60, 100));
    drawText(266.0f, 11.0f, 0.34f, rgba(255, 255, 255), "BACK [B]", true);
    drawText(13.0f, 10.0f, 0.45f, rgba(0, 90, 130, 190), "SAVE SLOTS");
    drawText(12.0f, 9.0f, 0.45f, rgba(0, 245, 255), "SAVE SLOTS");
    C2D_DrawLine(12.0f, 34.0f, rgba(0, 245, 255, 120), 308.0f, 34.0f, rgba(0, 255, 160, 95), 1.0f, 0.35f);

    for (int i = 0; i < 3; ++i) {
        const SaveData& sd = sim.slotPreviews[i];
        bool sel = (sim.saveSlotCursor == i);
        bool active = (sim.activeSlot == i);
        float y = 44.0f + i * 50.0f;
        uint32_t acc = active ? rgba(0, 255, 160) : rgba(75, 110, 155);
        if (sel) {
            uint8_t ga = static_cast<uint8_t>(55 + 35 * std::sin(static_cast<float>(sim.frames) * 0.16f));
            C2D_DrawRectSolid(10.0f, y - 2.0f, 0.32f, 210.0f, 48.0f, rgba(255, 235, 120, ga));
        }
        drawRectBorder(12.0f, y, 206.0f, 44.0f, sel ? 1.8f : 1.2f, rgba(12, 22, 42, 238), sel ? rgba(255, 235, 110) : acc);
        C2D_DrawRectSolid(14.0f, y + 2.0f, 0.36f, 202.0f, 6.0f, rgba(255, 255, 255, 14));
        C2D_DrawRectSolid(14.0f, y + 4.0f, 0.37f, 3.0f, 36.0f, sel ? rgba(255, 235, 110) : acc);

        char tbuf[48];
        std::snprintf(tbuf, sizeof(tbuf), "SLOT %d%s", i + 1, active ? "  [ACTIVE]" : "");
        drawText(24.0f, y + 6.0f, 0.40f, active ? rgba(0, 255, 160) : rgba(255, 255, 255), tbuf);

        char sbuf[64];
        std::snprintf(sbuf, sizeof(sbuf), "BITS:%" PRId32 "  BEST:%" PRId32 "s  K:%" PRId32,
                      sd.bits, sd.statsMaxSurvive, sd.statsKills);
        drawText(24.0f, y + 24.0f, 0.30f, rgba(205, 228, 248), sbuf);

        bool confirm = (sim.confirmDeleteSlot == i);
        drawRectBorder(224.0f, y, 84.0f, 44.0f, 1.4f, confirm ? rgba(130, 18, 30, 242) : rgba(42, 12, 20, 238),
                       confirm ? rgba(255, 220, 60) : rgba(255, 60, 90));
        C2D_DrawRectSolid(226.0f, y + 2.0f, 0.36f, 80.0f, 6.0f, rgba(255, 255, 255, 14));
        drawText(266.0f, y + 16.0f, 0.32f, rgba(255, 220, 220), confirm ? "CONFIRM?" : "DELETE", true);
    }

    drawRectBorder(12.0f, 200.0f, 144.0f, 30.0f, 1.3f, rgba(0, 72, 98, 242), rgba(0, 245, 255));
    C2D_DrawRectSolid(14.0f, 202.0f, 0.36f, 140.0f, 5.0f, rgba(255, 255, 255, 18));
    drawText(84.0f, 208.0f, 0.36f, rgba(255, 255, 255), "LOAD [A]", true);
    drawRectBorder(164.0f, 200.0f, 144.0f, 30.0f, 1.3f, rgba(44, 12, 22, 240), rgba(255, 60, 90));
    C2D_DrawRectSolid(166.0f, 202.0f, 0.36f, 140.0f, 5.0f, rgba(255, 255, 255, 14));
    drawText(236.0f, 208.0f, 0.36f, rgba(255, 205, 215),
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
