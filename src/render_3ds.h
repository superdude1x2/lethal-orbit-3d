#pragma once
#include "game_sim.h"
#include <citro2d.h>

namespace ns {

class Renderer3DS {
public:
    bool init();
    void shutdown();
    void render(const GameSim& sim);

private:
    C3D_RenderTarget* topTarget = nullptr;
    C3D_RenderTarget* botTarget = nullptr;
    C2D_TextBuf textBuf = nullptr;

    void drawText(float x, float y, float scale, uint32_t color, const char* str, bool centered = false);
    void drawRectBorder(float x, float y, float w, float h, float t, uint32_t fill, uint32_t border);
    void drawShip(float sx, float sy, float angle, int skinIdx, int hatIdx, float scale);
    void drawEnemyVisual(float ex, float ey, int type, float size, float angle,
                         float animAngle, bool hitFlash, bool shielded,
                         int bossOrbitals = 0, int bossSubShields = 0);
    void drawFocusBox(float x, float y, float w, float h, uint32_t fill,
                      uint32_t normalBorder, bool selected, int frameCounter);

    void renderTop(const GameSim& sim);
    void renderBottom(const GameSim& sim);
    void renderBottomTitle(const GameSim& sim);
    void renderBottomHud(const GameSim& sim);
    void renderBottomLevelUp(const GameSim& sim);
    void renderBottomPaused(const GameSim& sim);
    void renderBottomGameOver(const GameSim& sim);
    void renderBottomWardrobe(const GameSim& sim);
    void renderBottomAchievements(const GameSim& sim);
    void renderBottomArchive(const GameSim& sim);
    void renderBottomBestiary(const GameSim& sim);
    void renderBottomSaves(const GameSim& sim);
};

} // namespace ns
